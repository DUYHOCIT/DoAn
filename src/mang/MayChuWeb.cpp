#include "MayChuWeb.h"

#include <LittleFS.h>
#include <freertos/FreeRTOS.h>
#include <string.h>

#include "CauHinhPhanCung.h"
#include "../luuTru/QuanLyLogSd.h"
#include "../nghiepVu/XuLyGiaoThuc.h"

MayChuWeb *MayChuWeb::mayChuWebHienTai = nullptr;

MayChuWeb::MayChuWeb()
    : mayChuHttp(80),
      websocket("/ws"),
      hangSuKienWeb(nullptr),
      boXuLy(nullptr),
      boQuanLyLogSd(nullptr),
      daKhoiTao(false),
      daMountLittleFs(false),
      thoiDiemGhiLoiWeb(0) {}

void MayChuWeb::datBoXuLy(XuLyGiaoThuc &boXuLyMoi) {
    boXuLy = &boXuLyMoi;
}

void MayChuWeb::datQuanLyLogSd(QuanLyLogSd &boQuanLy) {
    boQuanLyLogSd = &boQuanLy;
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
        guiTepTinh(yeuCau, "/index.html", "text/html; charset=utf-8");
    });
    mayChuHttp.on("/index.html", HTTP_GET, [this](AsyncWebServerRequest *yeuCau) {
        guiTepTinh(yeuCau, "/index.html", "text/html; charset=utf-8");
    });
    mayChuHttp.on("/giaoDien.css", HTTP_GET, [this](AsyncWebServerRequest *yeuCau) {
        guiTepTinh(yeuCau, "/giaoDien.css", "text/css; charset=utf-8");
    });
    mayChuHttp.on("/giaoDien.js", HTTP_GET, [this](AsyncWebServerRequest *yeuCau) {
        guiTepTinh(yeuCau, "/giaoDien.js", "application/javascript; charset=utf-8");
    });
    mayChuHttp.on("/api/trang-thai", HTTP_GET, [this](AsyncWebServerRequest *yeuCau) {
        phucVuTrangThai(yeuCau);
    });
    mayChuHttp.on("/api/log/thong-tin", HTTP_GET, [this](AsyncWebServerRequest *yeuCau) {
        if (boQuanLyLogSd == nullptr) yeuCau->send(503, "application/json", "{\"loi\":\"chua_san_sang\"}");
        else boQuanLyLogSd->phucVuThongTin(yeuCau);
    });
    mayChuHttp.on("/api/log/phien", HTTP_GET, [this](AsyncWebServerRequest *yeuCau) {
        if (boQuanLyLogSd == nullptr) yeuCau->send(503, "application/json", "{\"loi\":\"chua_san_sang\"}");
        else boQuanLyLogSd->phucVuPhien(yeuCau);
    });
    mayChuHttp.on("/api/log/phien", HTTP_DELETE, [this](AsyncWebServerRequest *yeuCau) {
        if (boQuanLyLogSd == nullptr) yeuCau->send(503, "application/json", "{\"loi\":\"chua_san_sang\"}");
        else boQuanLyLogSd->phucVuXoaPhien(yeuCau);
    });
    mayChuHttp.on("/api/log/xem", HTTP_GET, [this](AsyncWebServerRequest *yeuCau) {
        if (boQuanLyLogSd == nullptr) yeuCau->send(503, "application/json", "{\"loi\":\"chua_san_sang\"}");
        else boQuanLyLogSd->phucVuXem(yeuCau);
    });
    mayChuHttp.on("/api/log/tai", HTTP_GET, [this](AsyncWebServerRequest *yeuCau) {
        if (boQuanLyLogSd == nullptr) yeuCau->send(503, "application/json", "{\"loi\":\"chua_san_sang\"}");
        else boQuanLyLogSd->phucVuTai(yeuCau);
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
    websocket.cleanupClients();
}

bool MayChuWeb::littleFsSanSang() const {
    return daMountLittleFs;
}

bool MayChuWeb::guiText(uint32_t idClient, const String &noiDung) {
    AsyncWebSocketClient *client = websocket.client(idClient);
    if (client == nullptr || client->status() != WS_CONNECTED) {
        return false;
    }
    client->text(noiDung);
    return true;
}

bool MayChuWeb::guiTextNeuRanh(uint32_t idClient, const String &noiDung) {
    AsyncWebSocketClient *client = websocket.client(idClient);
    if (client == nullptr || client->status() != WS_CONNECTED ||
        !client->canSend()) {
        return false;
    }
    client->text(noiDung);
    return true;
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
            return;
        }
        if (hangSuKienWeb != nullptr) {
            SuKienWeb suKien = {};
            suKien.loai = LoaiSuKienWeb::KetNoi;
            suKien.idClient = ketNoi->id();
            const String ip = ketNoi->remoteIP().toString();
            strlcpy(suKien.ip, ip.c_str(), sizeof(suKien.ip));
            if (xQueueSendToBack(hangSuKienWeb, &suKien, 0) != pdTRUE) {
                if (thoiDiemGhiLoiWeb == 0 ||
                    static_cast<uint32_t>(millis() - thoiDiemGhiLoiWeb) >= 1000) {
                    Serial.println("HANG_DOI_WEB_DAY");
                    thoiDiemGhiLoiWeb = millis();
                }
                ketNoi->close(1013, "Hàng đợi sự kiện Web đã đầy.");
            }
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
        if (xQueueSendToFront(hangSuKienWeb, &suKien, pdMS_TO_TICKS(20)) != pdTRUE &&
            (thoiDiemGhiLoiWeb == 0 ||
             static_cast<uint32_t>(millis() - thoiDiemGhiLoiWeb) >= 1000)) {
            Serial.println("HANG_DOI_WEB_DAY");
            thoiDiemGhiLoiWeb = millis();
        }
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
        if (boQuanLyLogSd != nullptr &&
            (thoiDiemGhiLoiWeb == 0 ||
             static_cast<uint32_t>(millis() - thoiDiemGhiLoiWeb) >= 1000)) {
            boQuanLyLogSd->ghiSuKien("SU_CO", "CANH_BAO", "LOI_GOI",
                ketNoi->id(), "", "", "frame_websocket_khong_hop_le");
            thoiDiemGhiLoiWeb = millis();
        }
        return;
    }

    suKien.loai = LoaiSuKienWeb::NhanDuLieu;
    suKien.doDai = static_cast<uint16_t>(doDai);
    memcpy(suKien.duLieu, duLieu, doDai);
    suKien.duLieu[doDai] = '\0';
    if (uxQueueSpacesAvailable(hangSuKienWeb) <= 4 ||
        xQueueSendToBack(hangSuKienWeb, &suKien, 0) != pdTRUE) {
        ketNoi->text("{\"loai\":\"loi\",\"ma\":\"hang_xu_ly_day\",\"thongDiep\":\"Robot đang bận, vui lòng gửi lại lệnh.\"}");
        if (thoiDiemGhiLoiWeb == 0 ||
            static_cast<uint32_t>(millis() - thoiDiemGhiLoiWeb) >= 1000) {
            Serial.println("HANG_DOI_WEB_DAY");
            thoiDiemGhiLoiWeb = millis();
        }
    }
}

void MayChuWeb::xuLyHangSuKien() {
    if (hangSuKienWeb == nullptr || boXuLy == nullptr) {
        return;
    }

    SuKienWeb suKien = {};
    for (uint8_t soSuKien = 0;
         soSuKien < 12 && xQueueReceive(hangSuKienWeb, &suKien, 0) == pdTRUE;
         ++soSuKien) {
        if (suKien.loai == LoaiSuKienWeb::KetNoi) {
            boXuLy->xuLyKetNoi(suKien.idClient, suKien.ip);
        } else if (suKien.loai == LoaiSuKienWeb::NgatKetNoi) {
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
    AsyncWebServerResponse *phanHoi =
        yeuCau->beginResponse(LittleFS, duongDan, loaiNoiDung);
    phanHoi->addHeader("Cache-Control", "no-store, no-cache, must-revalidate");
    yeuCau->send(phanHoi);
}

void MayChuWeb::phucVuTrangThai(AsyncWebServerRequest *yeuCau) {
    if (boXuLy == nullptr) {
        yeuCau->send(503, "application/json; charset=utf-8", "{\"online\":false}");
        return;
    }
    yeuCau->send(200, "application/json; charset=utf-8", boXuLy->taoJsonTrangThaiRest());
}

void MayChuWeb::phucVuKhongTimThay(AsyncWebServerRequest *yeuCau) {
    if (yeuCau->url().startsWith("/api/")) {
        yeuCau->send(404, "application/json; charset=utf-8",
                     "{\"loi\":\"khong_tim_thay_api\"}");
        return;
    }
    if (!daMountLittleFs) {
        yeuCau->send(503, "text/plain; charset=utf-8", "Giao diện chưa sẵn sàng.");
        return;
    }
    guiTepTinh(yeuCau, "/index.html", "text/html; charset=utf-8");
}
