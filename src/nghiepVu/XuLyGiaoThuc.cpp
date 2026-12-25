#include "XuLyGiaoThuc.h"

#include <ArduinoJson.h>
#include <initializer_list>
#include <math.h>
#include <string.h>

#include "CauHinhPhanCung.h"
#include "../mang/MayChuWeb.h"

namespace {

String taoJson(const JsonDocument &taiLieu) {
    String ketQua;
    serializeJson(taiLieu, ketQua);
    return ketQua;
}

bool docSoThuc(JsonVariantConst giaTri, float &ketQua) {
    if (!giaTri.is<float>() && !giaTri.is<int32_t>()) {
        return false;
    }
    ketQua = giaTri.as<float>();
    return isfinite(ketQua);
}

bool chiCoTruong(const JsonDocument &taiLieu, std::initializer_list<const char *> truongChoPhep) {
    const JsonObjectConst doiTuong = taiLieu.as<JsonObjectConst>();
    for (JsonPairConst cap : doiTuong) {
        const char *tenTruong = cap.key().c_str();
        bool timThay = false;
        for (const char *truong : truongChoPhep) {
            if (strcmp(tenTruong, truong) == 0) {
                timThay = true;
                break;
            }
        }
        if (!timThay) {
            return false;
        }
    }
    return true;
}

bool docSoNguyen(JsonVariantConst giaTri, int16_t &ketQua, int16_t toiThieu, int16_t toiDa) {
    float soThuc = 0.0f;
    if (!docSoThuc(giaTri, soThuc) || soThuc < toiThieu || soThuc > toiDa) {
        return false;
    }
    ketQua = static_cast<int16_t>(lroundf(soThuc));
    return true;
}

}

XuLyGiaoThuc::XuLyGiaoThuc(
    DieuKhienDongCo &dieuKhienDongCoMoi,
    DieuKhienTayGap &dieuKhienTayGapMoi,
    QuanLyPhien &quanLyPhienMoi,
    QuanLyLogSd &quanLyLogSdMoi,
    MayChuWeb &mayChuWebMoi)
    : dieuKhienDongCo(dieuKhienDongCoMoi),
      dieuKhienTayGap(dieuKhienTayGapMoi),
      quanLyPhien(quanLyPhienMoi),
      quanLyLogSd(quanLyLogSdMoi),
      mayChuWeb(mayChuWebMoi),
      heThongSanSang(false),
      thoiDiemTrangThaiCuoi(0),
      cheDoMang("DANG_KHOI_DONG"),
      cacIdClient{},
      cacDiaChiIp{},
      hanhDongDongCo("DUNG"),
      thoiDiemGhiHanhDong(0),
      thoiDiemGhiLoi(0),
      capSoDaGhi(2),
      gocGapBatDauLog(GOC_KHOI_DONG_TAY_GAP),
      vanTocGapDaGhi(0),
      trangThaiDaDongBo("{\"online\":false,\"trangThai\":\"KHOI_DONG\",\"cheDoMang\":\"DANG_KHOI_DONG\",\"idNguoiDangDieuKhien\":null,\"sdSanSang\":false,\"trangThaiSd\":\"KHONG_CO_THE\",\"sdConTrongMb\":0}") {}

void XuLyGiaoThuc::khoiTao(bool heThongSanSangMoi) {
    heThongSanSang = heThongSanSangMoi;
}

void XuLyGiaoThuc::xuLyKetNoi(uint32_t idClient, const char *ip) {
    uint8_t viTri = 0;
    for (; viTri < TOI_DA_CLIENT_WEBSOCKET; ++viTri) {
        if (cacIdClient[viTri] == idClient || cacIdClient[viTri] == 0) {
            break;
        }
    }
    if (viTri == TOI_DA_CLIENT_WEBSOCKET) {
        return;
    }
    cacIdClient[viTri] = idClient;
    strlcpy(cacDiaChiIp[viTri], ip == nullptr ? "" : ip, sizeof(cacDiaChiIp[viTri]));
    quanLyLogSd.ghiSuKien("NGUOI_DUNG", "THONG_TIN", "KET_NOI",
                          idClient, cacDiaChiIp[viTri]);
}

void XuLyGiaoThuc::guiLoi(uint32_t idClient, const char *ma, const char *thongDiep) {
    const uint32_t bayGio = millis();
    if (thoiDiemGhiLoi == 0 ||
        static_cast<uint32_t>(bayGio - thoiDiemGhiLoi) >= 1000) {
        const char *ip = layIpClient(idClient);
        const char *vaiTro = "";
        for (uint8_t i = 0; i < TOI_DA_CLIENT_WEBSOCKET; ++i) {
            if (cacIdClient[i] == idClient) {
                vaiTro = quanLyPhien.laQuanTri(idClient) ? "QUAN_TRI" :
                         quanLyPhien.laClientDaXacThuc(idClient) ? "DA_XAC_THUC" : "";
                break;
            }
        }
        quanLyLogSd.ghiSuCo("CANH_BAO", "LOI_GOI", layChuoiTrangThai(),
            idClient, ip, vaiTro, ma, dieuKhienDongCo.layGa(),
            dieuKhienDongCo.layLai(), dieuKhienDongCo.layXoay(),
            dieuKhienDongCo.layTocDoTrai(), dieuKhienDongCo.layTocDoPhai(),
            dieuKhienDongCo.layPwmTrai(), dieuKhienDongCo.layPwmPhai(),
            dieuKhienTayGap.layGocHienTai(), dieuKhienTayGap.layVanToc(),
            dieuKhienDongCo.layCapSo(), quanLyPhien.dangDungKhanCap(),
            quanLyPhien.layMsTuNhipTimCuoi(bayGio), cheDoMang.c_str());
        thoiDiemGhiLoi = bayGio;
    }
    JsonDocument taiLieu;
    taiLieu["loai"] = "loi";
    taiLieu["ma"] = ma;
    taiLieu["thongDiep"] = thongDiep;
    mayChuWeb.guiText(idClient, taoJson(taiLieu));
}

void XuLyGiaoThuc::guiThongBao(uint32_t idClient, const char *ma, const char *thongDiep) {
    JsonDocument taiLieu;
    taiLieu["loai"] = "thong_bao";
    taiLieu["ma"] = ma;
    taiLieu["thongDiep"] = thongDiep;
    mayChuWeb.guiText(idClient, taoJson(taiLieu));
}

void XuLyGiaoThuc::phatThongBaoChoClientKhac(
    uint32_t idBoQua,
    const char *ma,
    const char *thongDiep) {
    JsonDocument taiLieu;
    taiLieu["loai"] = "thong_bao";
    taiLieu["ma"] = ma;
    taiLieu["thongDiep"] = thongDiep;
    const String noiDung = taoJson(taiLieu);

    for (uint8_t chiSo = 0; chiSo < TOI_DA_CLIENT_WEBSOCKET; ++chiSo) {
        const uint32_t idClient = quanLyPhien.layIdClientDaXacThuc(chiSo);
        if (idClient != 0 && idClient != idBoQua) {
            mayChuWeb.guiText(idClient, noiDung);
        }
    }
}

const char *XuLyGiaoThuc::layIpClient(uint32_t idClient) const {
    for (uint8_t i = 0; i < TOI_DA_CLIENT_WEBSOCKET; ++i) {
        if (cacIdClient[i] == idClient) {
            return cacDiaChiIp[i];
        }
    }
    return "";
}

const char *XuLyGiaoThuc::layChuoiTrangThai() const {
    if (quanLyPhien.dangDungKhanCap()) {
        return "DUNG_KHAN_CAP";
    }
    if (quanLyPhien.dangMatKetNoi()) {
        return "MAT_KET_NOI";
    }
    if (fabsf(dieuKhienDongCo.layTocDoTrai()) > 0.1f ||
        fabsf(dieuKhienDongCo.layTocDoPhai()) > 0.1f ||
        dieuKhienTayGap.layVanToc() != 0) {
        return "DANG_HOAT_DONG";
    }
    return "CHO_LENH";
}

void XuLyGiaoThuc::themTrangThai(JsonDocument &taiLieu, uint32_t thoiGianHienTai) const {
    taiLieu["online"] = heThongSanSang;
    taiLieu["trangThai"] = layChuoiTrangThai();
    taiLieu["cheDoMang"] = cheDoMang;
    const uint32_t idChuLai = quanLyPhien.layIdNguoiDangDieuKhien();
    if (idChuLai == 0) {
        taiLieu["idNguoiDangDieuKhien"] = nullptr;
    } else {
        taiLieu["idNguoiDangDieuKhien"] = String(idChuLai);
    }
    taiLieu["ga"] = dieuKhienDongCo.layGa();
    taiLieu["lai"] = dieuKhienDongCo.layLai();
    taiLieu["xoay"] = dieuKhienDongCo.layXoay();
    taiLieu["tocDoTrai"] =
        roundf(dieuKhienDongCo.layTocDoTrai() * 10.0f) / 10.0f;
    taiLieu["tocDoPhai"] =
        roundf(dieuKhienDongCo.layTocDoPhai() * 10.0f) / 10.0f;
    taiLieu["pwmTrai"] = dieuKhienDongCo.layPwmTrai();
    taiLieu["pwmPhai"] = dieuKhienDongCo.layPwmPhai();
    taiLieu["gocServoHienTai"] =
        roundf(dieuKhienTayGap.layGocHienTai() * 10.0f) / 10.0f;
    taiLieu["vanTocGap"] = dieuKhienTayGap.layVanToc();
    taiLieu["capSo"] = dieuKhienDongCo.layCapSo();
    taiLieu["msTuNhipTimCuoi"] = quanLyPhien.layMsTuNhipTimCuoi(thoiGianHienTai);
    taiLieu["dungKhanCap"] = quanLyPhien.dangDungKhanCap();
    bool sdSanSang = false;
    char trangThaiSd[16];
    uint32_t sdConTrongMb = 0;
    quanLyLogSd.layTrangThai(sdSanSang, trangThaiSd, sizeof(trangThaiSd), sdConTrongMb);
    taiLieu["sdSanSang"] = sdSanSang;
    taiLieu["trangThaiSd"] = trangThaiSd;
    taiLieu["sdConTrongMb"] = sdConTrongMb;
}

void XuLyGiaoThuc::guiKetQuaXacThuc(uint32_t idClient, const KetQuaXacThuc &ketQua) {
    JsonDocument taiLieu;
    taiLieu["loai"] = "xac_thuc_ket_qua";
    taiLieu["thanhCong"] = ketQua.thanhCong;
    taiLieu["vaiTroDuocCap"] = ketQua.vaiTroDuocCap == VaiTro::QuanTri
                                   ? "QUAN_TRI"
                                   : ketQua.vaiTroDuocCap == VaiTro::DieuKhien
                                         ? "DIEU_KHIEN"
                                         : ketQua.vaiTroDuocCap == VaiTro::Xem
                                               ? "XEM"
                                               : ketQua.vaiTroDuocCap == VaiTro::XemChoQuyen
                                                     ? "XEM_CHO_QUYEN"
                                                     : "CHUA_XAC_THUC";
    taiLieu["idClient"] = String(idClient);
    if (ketQua.idNguoiDangDieuKhien == 0) {
        taiLieu["idNguoiDangDieuKhien"] = nullptr;
    } else {
        taiLieu["idNguoiDangDieuKhien"] = String(ketQua.idNguoiDangDieuKhien);
    }
    taiLieu["ma"] = ketQua.ma;
    mayChuWeb.guiText(idClient, taoJson(taiLieu));
}

void XuLyGiaoThuc::xuLyGoi(uint32_t idClient, const char *duLieu) {
    JsonDocument taiLieu;
    const DeserializationError loiPhanTich = deserializeJson(taiLieu, duLieu);
    if (loiPhanTich || !taiLieu.is<JsonObject>()) {
        guiLoi(idClient, "json_khong_hop_le", "Gói tin phải là một đối tượng JSON hợp lệ.");
        return;
    }

    if (!taiLieu["loai"].is<const char *>()) {
        guiLoi(idClient, "thieu_truong", "Gói tin cần trường loai dạng chuỗi.");
        return;
    }
    const char *loai = taiLieu["loai"].as<const char *>();
    if (strcmp(loai, "xac_thuc") == 0) {
        if (!chiCoTruong(taiLieu, {"loai", "vaiTro", "maPin", "thoiGianThucSec", "muiGioPhut"}) ||
            !taiLieu["vaiTro"].is<const char *>() ||
            (!taiLieu["maPin"].isUnbound() && !taiLieu["maPin"].is<const char *>()) ||
            taiLieu["thoiGianThucSec"].isUnbound() != taiLieu["muiGioPhut"].isUnbound() ||
            (!taiLieu["thoiGianThucSec"].isUnbound() &&
             (!taiLieu["thoiGianThucSec"].is<uint32_t>() || !taiLieu["muiGioPhut"].is<int16_t>()))) {
            guiLoi(idClient, "gia_tri_khong_hop_le", "Gói xac_thuc có trường lạ hoặc sai kiểu.");
            return;
        }
        if (!taiLieu["thoiGianThucSec"].isUnbound()) {
            quanLyLogSd.datDongBoThoiGian(
                taiLieu["thoiGianThucSec"].as<uint32_t>(),
                taiLieu["muiGioPhut"].as<int16_t>());
        }
        const char *vaiTro = taiLieu["vaiTro"].as<const char *>();
        const char *maPin = taiLieu["maPin"] | "";
        const KetQuaXacThuc ketQua = quanLyPhien.xacThuc(idClient, vaiTro, maPin, millis());
        const char *vaiTroCap = ketQua.vaiTroDuocCap == VaiTro::QuanTri ? "QUAN_TRI" :
                                ketQua.vaiTroDuocCap == VaiTro::DieuKhien ? "DIEU_KHIEN" :
                                ketQua.vaiTroDuocCap == VaiTro::XemChoQuyen ? "XEM_CHO_QUYEN" : "XEM";
        const char *ip = layIpClient(idClient);
        quanLyLogSd.ghiSuKien("NGUOI_DUNG",
            ketQua.thanhCong ? "THONG_TIN" : "CANH_BAO",
            ketQua.thanhCong ? "XAC_THUC_OK" : "XAC_THUC_LOI",
            idClient, ip, ketQua.thanhCong ? vaiTroCap : vaiTro,
            ketQua.ma);
        if (ketQua.thanhCong && strcmp(ketQua.ma, "duoc_cap_quyen") == 0) {
            quanLyLogSd.ghiSuKien("NGUOI_DUNG", "THONG_TIN", "CAP_QUYEN_LAI",
                                  idClient, ip, vaiTroCap);
        }
        guiKetQuaXacThuc(idClient, ketQua);
        return;
    }

    if (strcmp(loai, "nhip_tim") == 0) {
        if (!chiCoTruong(taiLieu, {"loai", "thoiGianGuiMs"}) ||
            !taiLieu["thoiGianGuiMs"].is<uint32_t>()) {
            guiLoi(idClient, "thieu_truong", "Gói nhip_tim cần thoiGianGuiMs dạng số nguyên không âm.");
            return;
        }
        const uint32_t thoiGianGui = taiLieu["thoiGianGuiMs"].as<uint32_t>();
        quanLyPhien.xuLyNhipTim(idClient, millis());
        JsonDocument pong;
        pong["loai"] = "pong";
        pong["thoiGianGuiMs"] = thoiGianGui;
        pong["thoiGianNhanMs"] = millis();
        mayChuWeb.guiText(idClient, taoJson(pong));
        return;
    }

    if (!quanLyPhien.laClientDaXacThuc(idClient)) {
        guiLoi(idClient, "chua_xac_thuc", "Hãy gửi gói xac_thuc trước khi dùng chức năng này.");
        return;
    }

    if (strcmp(loai, "dieu_khien") == 0) {
        if (!chiCoTruong(taiLieu, {"loai", "ga", "lai", "xoay", "vanTocGap", "capSo"})) {
            guiLoi(idClient, "gia_tri_khong_hop_le", "Gói dieu_khien có trường không được hỗ trợ.");
            return;
        }
        if (!heThongSanSang) {
            guiLoi(idClient, "he_thong_chua_san_sang", "Cơ cấu chưa khởi tạo đầy đủ, lệnh điều khiển bị khóa.");
            return;
        }
        if (!quanLyPhien.coQuyenDieuKhien(idClient)) {
            quanLyLogSd.ghiSuKien("NGUOI_DUNG", "CANH_BAO", "TU_CHOI_QUYEN",
                                  idClient, layIpClient(idClient), "",
                                  "lenh_dieu_khien_khong_co_quyen");
            guiLoi(idClient, "khong_co_quyen_dieu_khien", "Client này không có quyền điều khiển.");
            return;
        }

        int16_t ga = 0;
        int16_t lai = 0;
        int16_t xoay = 0;
        int16_t vanTocGap = 0;
        float capSoThuc = 0.0f;
        if (!docSoNguyen(taiLieu["ga"], ga, -100, 100) ||
            !docSoNguyen(taiLieu["lai"], lai, -100, 100) ||
            !docSoNguyen(taiLieu["xoay"], xoay, -100, 100) ||
            !docSoNguyen(taiLieu["vanTocGap"], vanTocGap, -100, 100) ||
            !docSoThuc(taiLieu["capSo"], capSoThuc) ||
            capSoThuc < 1.0f || capSoThuc > 3.0f || floorf(capSoThuc) != capSoThuc) {
            guiLoi(idClient, "gia_tri_ngoai_pham_vi", "Các trường ga, lai, xoay, vanTocGap hoặc capSo không hợp lệ.");
            return;
        }

        quanLyPhien.xuLyNhipTim(idClient, millis());
        const char *hanhDong = abs(xoay) > VUNG_CHET
            ? (xoay > 0 ? "XOAY_PHAI" : "XOAY_TRAI")
            : abs(ga) <= VUNG_CHET ? "DUNG"
            : abs(lai) <= VUNG_CHET ? (ga > 0 ? "TIEN" : "LUI")
            : lai > 0 ? "RE_PHAI" : "RE_TRAI";
        const bool doiHanhDong = strcmp(hanhDong, hanhDongDongCo) != 0;
        dieuKhienDongCo.datLenh(ga, lai, xoay, static_cast<uint8_t>(capSoThuc));
        const int16_t vanTocGapCu = dieuKhienTayGap.layVanToc();
        const float gocBatDau = dieuKhienTayGap.layGocHienTai();
        dieuKhienTayGap.datVanToc(vanTocGap);
        const int16_t vanTocGapMoi = dieuKhienTayGap.layVanToc();
        const bool batDauChay = strcmp(hanhDongDongCo, "DUNG") == 0 &&
                                strcmp(hanhDong, "DUNG") != 0;
        const bool dungChay = strcmp(hanhDongDongCo, "DUNG") != 0 &&
                              strcmp(hanhDong, "DUNG") == 0;
        if (doiHanhDong && (batDauChay || dungChay)) {
            quanLyLogSd.ghiDongCo(
                "THONG_TIN", batDauChay ? "BAT_DAU_CHAY" : "DUNG_CHAY",
                idClient, layIpClient(idClient), dieuKhienDongCo.layGa(),
                dieuKhienDongCo.layLai(), dieuKhienDongCo.layXoay(),
                dieuKhienTayGap.layGocHienTai(), dieuKhienDongCo.layCapSo(),
                "LENH_DIEU_KHIEN");
            strlcpy(hanhDongDongCo, hanhDong, sizeof(hanhDongDongCo));
        }
        const uint8_t capSo = static_cast<uint8_t>(capSoThuc);
        if (capSo != capSoDaGhi) {
            quanLyLogSd.ghiDongCo(
                "THONG_TIN", "DOI_CAP_SO", idClient, layIpClient(idClient),
                dieuKhienDongCo.layGa(), dieuKhienDongCo.layLai(),
                dieuKhienDongCo.layXoay(), dieuKhienTayGap.layGocHienTai(),
                capSo, "CAP_SO_THAY_DOI");
            capSoDaGhi = static_cast<uint8_t>(capSo);
        }
        if (vanTocGapMoi != vanTocGapCu) {
            if (vanTocGapMoi != 0 && vanTocGapCu == 0) {
                gocGapBatDauLog = gocBatDau;
            }
            vanTocGapDaGhi = vanTocGapMoi;
        }
        return;
    }

    if (strcmp(loai, "dung_khan_cap") == 0) {
        if (!chiCoTruong(taiLieu, {"loai"})) {
            guiLoi(idClient, "gia_tri_khong_hop_le", "Gói dung_khan_cap không được chứa trường khác.");
            return;
        }
        if (quanLyPhien.laQuanTri(idClient) || quanLyPhien.coQuyenDieuKhien(idClient)) {
            const char *ipNguoiGui = layIpClient(idClient);
            const char *vaiTroNguoiGui = quanLyPhien.laQuanTri(idClient)
                ? "QUAN_TRI" : "DIEU_KHIEN";
            quanLyLogSd.ghiSuCo("NGHIEM_TRONG", "DUNG_KHAN_CAP",
            layChuoiTrangThai(), idClient, ipNguoiGui, vaiTroNguoiGui,
            "E_STOP_TRUOC_KHI_DUNG", dieuKhienDongCo.layGa(), dieuKhienDongCo.layLai(),
            dieuKhienDongCo.layXoay(), dieuKhienDongCo.layTocDoTrai(),
            dieuKhienDongCo.layTocDoPhai(), dieuKhienDongCo.layPwmTrai(),
            dieuKhienDongCo.layPwmPhai(), dieuKhienTayGap.layGocHienTai(),
            dieuKhienTayGap.layVanToc(), dieuKhienDongCo.layCapSo(), true,
            quanLyPhien.layMsTuNhipTimCuoi(millis()), cheDoMang.c_str());
        }
        const char *maLoi = nullptr;
        if (!quanLyPhien.yeuCauDungKhanCap(idClient, maLoi)) {
            guiLoi(idClient, maLoi, "Chỉ Admin hoặc chủ lái hiện tại được dừng khẩn cấp.");
            return;
        }
        strlcpy(hanhDongDongCo, "DUNG", sizeof(hanhDongDongCo));
        vanTocGapDaGhi = 0;
        guiThongBao(idClient, maLoi, "Đã khóa dừng khẩn cấp.");
        return;
    }

    if (strcmp(loai, "mo_khoa") == 0) {
        if (!chiCoTruong(taiLieu, {"loai", "maPin"}) || !taiLieu["maPin"].is<const char *>()) {
            guiLoi(idClient, "gia_tri_khong_hop_le", "Gói mo_khoa cần maPin dạng chuỗi.");
            return;
        }
        const char *maLoi = nullptr;
        const char *maPin = taiLieu["maPin"].as<const char *>();
        if (!quanLyPhien.moKhoaDungKhanCap(idClient, maPin, maLoi)) {
            guiLoi(idClient, maLoi, "Chỉ Admin với mã PIN hợp lệ được mở khóa.");
            return;
        }
        const char *ipAdmin = layIpClient(idClient);
        quanLyLogSd.ghiSuKien("NGUOI_DUNG", "CANH_BAO", "MO_KHOA_ESTOP",
                              idClient, ipAdmin, "QUAN_TRI");
        guiThongBao(idClient, maLoi, "Đã mở khóa dừng khẩn cấp.");
        return;
    }

    if (strcmp(loai, "chiem_quyen") == 0) {
        if (!chiCoTruong(taiLieu, {"loai"})) {
            guiLoi(idClient, "gia_tri_khong_hop_le", "Gói chiem_quyen không được chứa trường khác.");
            return;
        }
        uint32_t idChuCu = 0;
        const char *maLoi = nullptr;
        if (!quanLyPhien.chiemQuyen(idClient, idChuCu, maLoi)) {
            guiLoi(idClient, maLoi, "Không thể chiếm quyền điều khiển.");
            return;
        }
        if (idChuCu != 0 && idChuCu != idClient) {
            const char *ipChuCu = layIpClient(idChuCu);
            char chiTiet[72];
            snprintf(chiTiet, sizeof(chiTiet), "chu_cu_%lu_ip_%s",
                     static_cast<unsigned long>(idChuCu), ipChuCu);
            quanLyLogSd.ghiSuKien("NGUOI_DUNG", "CANH_BAO", "ADMIN_CHIEM_QUYEN",
                                  idClient, layIpClient(idClient), "QUAN_TRI", chiTiet);
            guiThongBao(idChuCu, "mat_quyen_dieu_khien", "Quyền điều khiển đã được Admin tiếp quản.");
        }
        strlcpy(hanhDongDongCo, "DUNG", sizeof(hanhDongDongCo));
        vanTocGapDaGhi = 0;
        guiThongBao(idClient, maLoi, "Admin đã nhận quyền điều khiển.");
        return;
    }

    if (strcmp(loai, "nhan_quyen") == 0) {
        if (!chiCoTruong(taiLieu, {"loai"})) {
            guiLoi(idClient, "gia_tri_khong_hop_le", "Gói nhan_quyen không được chứa trường khác.");
            return;
        }
        if (!heThongSanSang) {
            guiLoi(idClient, "he_thong_chua_san_sang", "Cơ cấu chưa khởi tạo đầy đủ, chưa thể nhận quyền lái.");
            return;
        }
        const char *maLoi = nullptr;
        if (!quanLyPhien.nhanQuyen(idClient, maLoi)) {
            quanLyLogSd.ghiSuKien("NGUOI_DUNG", "CANH_BAO", "TU_CHOI_QUYEN",
                                  idClient, layIpClient(idClient), "", maLoi);
            guiLoi(idClient, maLoi, "Chưa thể nhận quyền điều khiển.");
            return;
        }
        quanLyLogSd.ghiSuKien("NGUOI_DUNG", "THONG_TIN",
                              "CAP_QUYEN_LAI", idClient, layIpClient(idClient), "DIEU_KHIEN");
        guiThongBao(idClient, maLoi, "Bạn đã nhận quyền điều khiển.");
        return;
    }

    if (strcmp(loai, "thoat_dieu_khien") == 0) {
        if (!chiCoTruong(taiLieu, {"loai"})) {
            guiLoi(idClient, "gia_tri_khong_hop_le", "Gói thoat_dieu_khien có trường không được hỗ trợ.");
            return;
        }
        const char *maLoi = nullptr;
        if (!quanLyPhien.thoatDieuKhien(idClient, maLoi)) {
            guiLoi(idClient, maLoi, "Client này không phải chủ lái hiện tại.");
            return;
        }
        strlcpy(hanhDongDongCo, "DUNG", sizeof(hanhDongDongCo));
        vanTocGapDaGhi = 0;
        quanLyLogSd.ghiSuKien("NGUOI_DUNG", "THONG_TIN", "NHA_QUYEN",
                              idClient, layIpClient(idClient));
        guiThongBao(idClient, maLoi, "Đã dừng và giải phóng quyền điều khiển.");
        return;
    }

    if (strcmp(loai, "cau_hinh_ram") == 0) {
        if (!chiCoTruong(taiLieu, {"loai", "heSoCanBangTrai", "heSoCanBangPhai", "gocKepAnToan", "gocMoAnToan"})) {
            guiLoi(idClient, "gia_tri_khong_hop_le", "Gói cau_hinh_ram có trường không được hỗ trợ.");
            return;
        }
        if (!heThongSanSang) {
            guiLoi(idClient, "he_thong_chua_san_sang", "Robot chưa sẵn sàng nhận cấu hình.");
            return;
        }
        if (!quanLyPhien.laQuanTri(idClient)) {
            guiLoi(idClient, "khong_co_quyen_quan_tri", "Chỉ Admin được thay đổi cấu hình RAM.");
            return;
        }
        float heSoTrai = 0.0f;
        float heSoPhai = 0.0f;
        float gocKep = 0.0f;
        float gocMo = 0.0f;
        if (!docSoThuc(taiLieu["heSoCanBangTrai"], heSoTrai) ||
            !docSoThuc(taiLieu["heSoCanBangPhai"], heSoPhai) ||
            !docSoThuc(taiLieu["gocKepAnToan"], gocKep) ||
            !docSoThuc(taiLieu["gocMoAnToan"], gocMo) ||
            heSoTrai < HE_SO_CAN_BANG_TOI_THIEU || heSoTrai > HE_SO_CAN_BANG_TOI_DA ||
            heSoPhai < HE_SO_CAN_BANG_TOI_THIEU || heSoPhai > HE_SO_CAN_BANG_TOI_DA ||
            gocKep < GOC_KEP_AN_TOAN || gocKep >= gocMo || gocMo > GOC_MO_AN_TOAN ||
            !dieuKhienTayGap.datGioiHanGoc(gocKep, gocMo) ||
            !dieuKhienDongCo.datHeSoCanBang(heSoTrai, heSoPhai)) {
            guiLoi(idClient, "gia_tri_ngoai_pham_vi", "Cấu hình RAM nằm ngoài giới hạn an toàn.");
            return;
        }

        char chiTietCauHinh[72];
        snprintf(chiTietCauHinh, sizeof(chiTietCauHinh), "he_so_%.2f_%.2f_goc_%.1f_%.1f",
                 heSoTrai, heSoPhai, gocKep, gocMo);
        quanLyLogSd.ghiSuKien("HE_THONG", "THONG_TIN", "CAU_HINH_RAM",
                              idClient, layIpClient(idClient), "QUAN_TRI", chiTietCauHinh);
        JsonDocument ketQua;
        ketQua["loai"] = "cau_hinh_ram_ket_qua";
        ketQua["thanhCong"] = true;
        ketQua["heSoCanBangTrai"] = dieuKhienDongCo.layHeSoCanBangTrai();
        ketQua["heSoCanBangPhai"] = dieuKhienDongCo.layHeSoCanBangPhai();
        ketQua["gocKepAnToan"] = dieuKhienTayGap.layGocKep();
        ketQua["gocMoAnToan"] = dieuKhienTayGap.layGocMo();
        mayChuWeb.guiText(idClient, taoJson(ketQua));
        return;
    }

    guiLoi(idClient, "loai_lenh_khong_ho_tro", "Loại lệnh không được hỗ trợ.");
}

void XuLyGiaoThuc::xuLyNgatKetNoi(uint32_t idClient, uint32_t thoiGianHienTai) {
    const bool laChuLai = quanLyPhien.layIdNguoiDangDieuKhien() == idClient;
    const char *ip = layIpClient(idClient);
    uint8_t viTri = TOI_DA_CLIENT_WEBSOCKET;
    for (uint8_t i = 0; i < TOI_DA_CLIENT_WEBSOCKET; ++i) {
        if (cacIdClient[i] == idClient) {
            viTri = i;
            break;
        }
    }
    quanLyLogSd.ghiSuKien("NGUOI_DUNG", "THONG_TIN", "NGAT_KET_NOI",
                          idClient, ip, "", laChuLai ? "dang_la_chu_lai" : "khong_phai_chu_lai");
    if (laChuLai) {
        quanLyLogSd.ghiSuCo("LOI", "MAT_KET_NOI_CHU_LAI",
            layChuoiTrangThai(), idClient, ip, "",
            "chu_lai_ngat_ket_noi", dieuKhienDongCo.layGa(), dieuKhienDongCo.layLai(),
            dieuKhienDongCo.layXoay(), dieuKhienDongCo.layTocDoTrai(),
            dieuKhienDongCo.layTocDoPhai(), dieuKhienDongCo.layPwmTrai(),
            dieuKhienDongCo.layPwmPhai(), dieuKhienTayGap.layGocHienTai(),
            dieuKhienTayGap.layVanToc(), dieuKhienDongCo.layCapSo(),
            quanLyPhien.dangDungKhanCap(), quanLyPhien.layMsTuNhipTimCuoi(thoiGianHienTai),
            cheDoMang.c_str());
    }
    if (viTri < TOI_DA_CLIENT_WEBSOCKET) {
        cacIdClient[viTri] = 0;
        memset(cacDiaChiIp[viTri], 0, sizeof(cacDiaChiIp[viTri]));
    }
    quanLyPhien.xuLyNgatKetNoi(idClient, thoiGianHienTai);
    if (laChuLai) {
        strlcpy(hanhDongDongCo, "DUNG", sizeof(hanhDongDongCo));
        vanTocGapDaGhi = 0;
    }
}

void XuLyGiaoThuc::capNhat(uint32_t thoiGianHienTai, const String &cheDoMangHienTai) {
    if (quanLyPhien.dangDungKhanCap() ||
        quanLyPhien.dangMatKetNoi() ||
        quanLyPhien.layIdNguoiDangDieuKhien() == 0) {
        strlcpy(hanhDongDongCo, "DUNG", sizeof(hanhDongDongCo));
        vanTocGapDaGhi = 0;
    }
    if (vanTocGapDaGhi != 0 && dieuKhienTayGap.layVanToc() == 0) {
        const float gocHienTai = dieuKhienTayGap.layGocHienTai();
        const bool chamGioiHan = gocHienTai <= dieuKhienTayGap.layGocKep() ||
                                 gocHienTai >= dieuKhienTayGap.layGocMo();
        if (chamGioiHan) {
            const uint32_t idChuLai = quanLyPhien.layIdNguoiDangDieuKhien();
            quanLyLogSd.ghiTayGap("CANH_BAO", "CHAM_GIOI_HAN",
                idChuLai, layIpClient(idChuLai),
                gocHienTai, "GIOI_HAN_GOC_AN_TOAN");
        }
        vanTocGapDaGhi = 0;
    }
    if (cheDoMang != cheDoMangHienTai) {
        cheDoMang = cheDoMangHienTai;
        quanLyLogSd.ghiSuKien("HE_THONG", "THONG_TIN", "DOI_CHE_DO_MANG",
                              0, "", "", cheDoMang.c_str());
    }
    phatSuKienPhienTrong();
    phatTrangThai(thoiGianHienTai);
}

String XuLyGiaoThuc::taoJsonTrangThaiRest() const {
    char banSao[sizeof(trangThaiDaDongBo)];
    portENTER_CRITICAL(&khoaTrangThai);
    memcpy(banSao, trangThaiDaDongBo, sizeof(banSao));
    portEXIT_CRITICAL(&khoaTrangThai);
    return String(banSao);
}

void XuLyGiaoThuc::phatTrangThai(uint32_t thoiGianHienTai) {
    if (static_cast<uint32_t>(thoiGianHienTai - thoiDiemTrangThaiCuoi) <
        CHU_KY_TRANG_THAI_MS) {
        return;
    }
    thoiDiemTrangThaiCuoi = thoiGianHienTai;

    JsonDocument taiLieu;
    taiLieu["loai"] = "trang_thai";
    themTrangThai(taiLieu, thoiGianHienTai);
    const String noiDung = taoJson(taiLieu);
    if (noiDung.length() >= sizeof(trangThaiDaDongBo)) {
        for (uint8_t chiSo = 0; chiSo < TOI_DA_CLIENT_WEBSOCKET; ++chiSo) {
            const uint32_t idClient = quanLyPhien.layIdClientDaXacThuc(chiSo);
            if (idClient != 0) {
                guiLoi(idClient, "trang_thai_qua_dai", "Không thể tạo gói trạng thái trong giới hạn cho phép.");
            }
        }
        return;
    }

    char banSao[sizeof(trangThaiDaDongBo)] = {};
    noiDung.toCharArray(banSao, sizeof(banSao));
    portENTER_CRITICAL(&khoaTrangThai);
    memcpy(trangThaiDaDongBo, banSao, sizeof(trangThaiDaDongBo));
    portEXIT_CRITICAL(&khoaTrangThai);

    for (uint8_t chiSo = 0; chiSo < TOI_DA_CLIENT_WEBSOCKET; ++chiSo) {
        const uint32_t idClient = quanLyPhien.layIdClientDaXacThuc(chiSo);
        if (idClient != 0) {
            mayChuWeb.guiTextNeuRanh(idClient, noiDung);
        }
    }
}

void XuLyGiaoThuc::phatSuKienPhienTrong() {
    uint32_t idChuCu = 0;
    if (!quanLyPhien.laySuKienPhienDaTrong(idChuCu)) {
        return;
    }
    phatThongBaoChoClientKhac(
        idChuCu,
        "phien_da_trong",
        "Robot đã giải phóng quyền điều khiển; client đang chờ có thể gửi nhan_quyen.");
}
