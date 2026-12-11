#include "MayChuWeb.h"

#include <LittleFS.h>
#include <freertos/FreeRTOS.h>
#include <string.h>

#include "CauHinhPhanCung.h"
#include "../nghiepVu/XuLyGiaoThuc.h"

MayChuWeb *MayChuWeb::mayChuWebHienTai = nullptr;

MayChuWeb::MayChuWeb()
    : mayChuHttp(80),
      websocket("/ws"),
      hangSuKienWeb(nullptr),
      boXuLy(nullptr),
      daKhoiTao(false),
      daMountLittleFs(false) {}

void MayChuWeb::datBoXuLy(XuLyGiaoThuc &boXuLyMoi) {
    boXuLy = &boXuLyMoi;
}

bool MayChuWeb::khoiTao() {
    if (daKhoiTao) {
        return false;
    }
    mayChuWebHienTai = this;
    hangSuKienWeb = xQueueCreate(SO_SU_KIEN_CHO_XU_LY, sizeof(SuKienWeb));
    daMountLittleFs = LittleFS.begin(false);
    websocket.onEvent(nhanSuKienWebSocket);
    mayChuHttp.addHandler(&websocket);

    mayChuHttp.on("/", HTTP_GET, [this](AsyncWebServerRequest *yeuCau) {
        guiTepTinh(yeuCau, "/index.html", "text/html");
    });
    mayChuHttp.on("/index.html", HTTP_GET, [this](AsyncWebServerRequest *yeuCau) {
        guiTepTinh(yeuCau, "/index.html", "text/html");
    });
    mayChuHttp.on("/giaoDien.css", HTTP_GET, [this](AsyncWebServerRequest *yeuCau) {
        guiTepTinh(yeuCau, "/giaoDien.css", "text/css");
    });
    mayChuHttp.on("/giaoDien.js", HTTP_GET, [this](AsyncWebServerRequest *yeuCau) {
        guiTepTinh(yeuCau, "/giaoDien.js", "application/javascript");
    });
    mayChuHttp.on("/api/trang-thai", HTTP_GET, [this](AsyncWebServerRequest *yeuCau) {
        phucVuTrangThai(yeuCau);
    });
    mayChuHttp.onNotFound([this](AsyncWebServerRequest *yeuCau) {
        phucVuKhongTimThay(yeuCau);
    });
    mayChuHttp.begin();
    daKhoiTao = true;
    return hangSuKienWeb != nullptr;
}

void MayChuWeb::capNhat() {
    xuLyHangSuKien();
    websocket.cleanupClients(TOI_DA_CLIENT_WEBSOCKET);
}

bool MayChuWeb::littleFsSanSang() const {
    return daMountLittleFs;
}

bool MayChuWeb::guiText(uint32_t idClient, const String &noiDung) {
    return websocket.text(idClient, noiDung);
}

void MayChuWeb::nhanSuKienWebSocket(
    AsyncWebSocket *mayChu,
    AsyncWebSocketClient *ketNoi,
    AwsEventType loaiSuKien,
    void *doiSo,
    uint8_t *duLieu,
    size_t doDai) {
    if (mayChuWebHienTai != nullptr) {
        mayChuWebHienTai->xuLySuKienWebSocket(mayChu, ketNoi, loaiSuKien, doiSo, duLieu, doDai);
    }
}

void MayChuWeb::xuLySuKienWebSocket(
    AsyncWebSocket *mayChu,
    AsyncWebSocketClient *ketNoi,
    AwsEventType loaiSuKien,
    void *doiSo,
    uint8_t *duLieu,
    size_t doDai) {
    if (loaiSuKien == WS_EVT_CONNECT) {
        if (mayChu->count() > TOI_DA_CLIENT_WEBSOCKET) {
            ketNoi->close(1008, "Vượt quá giới hạn client.");
        }
        return;
    }

    if (hangSuKienWeb == nullptr) {
        return;
    }

    SuKienWeb suKien = {};
    suKien.idClient = ketNoi->id();

    if (loaiSuKien == WS_EVT_DISCONNECT) {
        suKien.loai = LoaiSuKienWeb::NgatKetNoi;
        xQueueSendToBack(hangSuKienWeb, &suKien, 0);
        return;
    }

    if (loaiSuKien != WS_EVT_DATA) {
        return;
    }

    AwsFrameInfo *thongTinKhung = static_cast<AwsFrameInfo *>(doiSo);
    if (thongTinKhung == nullptr || thongTinKhung->opcode != WS_TEXT ||
        !thongTinKhung->final || thongTinKhung->index != 0 ||
        thongTinKhung->len != doDai || doDai > DO_DAI_JSON_TOI_DA) {
        ketNoi->text("{\"loai\":\"loi\",\"ma\":\"json_khong_hop_le\",\"thongDiep\":\"Chỉ nhận gói JSON văn bản hoàn chỉnh trong giới hạn cho phép.\"}");
        return;
    }

    suKien.loai = LoaiSuKienWeb::NhanDuLieu;
    suKien.doDai = static_cast<uint16_t>(doDai);
    memcpy(suKien.duLieu, duLieu, doDai);
    suKien.duLieu[doDai] = '\0';
    if (xQueueSendToBack(hangSuKienWeb, &suKien, 0) != pdTRUE) {
        ketNoi->text("{\"loai\":\"loi\",\"ma\":\"hang_xu_ly_day\",\"thongDiep\":\"Robot đang bận, vui lòng gửi lại lệnh.\"}");
    }
}

void MayChuWeb::xuLyHangSuKien() {
    if (hangSuKienWeb == nullptr || boXuLy == nullptr) {
        return;
    }

    SuKienWeb suKien = {};
    for (uint8_t soSuKien = 0;
         soSuKien < 4 && xQueueReceive(hangSuKienWeb, &suKien, 0) == pdTRUE;
         ++soSuKien) {
        if (suKien.loai == LoaiSuKienWeb::NgatKetNoi) {
            boXuLy->xuLyNgatKetNoi(suKien.idClient, millis());
        } else {
            boXuLy->xuLyGoi(suKien.idClient, suKien.duLieu);
        }
    }
}

void MayChuWeb::guiTepTinh(
    AsyncWebServerRequest *yeuCau,
    const char *duongDan,
    const char *loaiNoiDung) {
    if (!daMountLittleFs) {
        yeuCau->send(503, "text/plain; charset=utf-8", "Giao diện chưa sẵn sàng.");
        return;
    }
    yeuCau->send(LittleFS, duongDan, loaiNoiDung);
}

void MayChuWeb::phucVuTrangThai(AsyncWebServerRequest *yeuCau) {
    if (boXuLy == nullptr) {
        yeuCau->send(503, "application/json; charset=utf-8", "{\"online\":false}");
        return;
    }
    yeuCau->send(200, "application/json; charset=utf-8", boXuLy->taoJsonTrangThaiRest());
}

void MayChuWeb::phucVuKhongTimThay(AsyncWebServerRequest *yeuCau) {
    if (!daMountLittleFs) {
        yeuCau->send(503, "text/plain; charset=utf-8", "Giao diện chưa sẵn sàng.");
        return;
    }
    yeuCau->send(LittleFS, "/index.html", "text/html; charset=utf-8");
}
