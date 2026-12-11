#include "QuanLyPhien.h"

#include <string.h>

#include "CauHinhPhanCung.h"

QuanLyPhien::QuanLyPhien(DieuKhienDongCo &dieuKhienDongCoMoi, DieuKhienTayGap &dieuKhienTayGapMoi)
    : dieuKhienDongCo(dieuKhienDongCoMoi),
      dieuKhienTayGap(dieuKhienTayGapMoi),
      idNguoiDangDieuKhien(0),
      thoiDiemNhipTimCuoi(0),
      thoiDiemMatKetNoi(0),
      idChuCuChoThongBao(0),
      coChuLai(false),
      chuLaiMatKetNoi(false),
      dungKhanCapDangKhoa(false),
      coSuKienPhienDaTrong(false) {
    khoiTao();
}

void QuanLyPhien::khoiTao() {
    for (uint8_t i = 0; i < TOI_DA_CLIENT_WEBSOCKET; ++i) {
        cacClient[i].id = 0;
        cacClient[i].vaiTro = VaiTro::ChuaXacThuc;
        cacClient[i].dangHoatDong = false;
    }
    idNguoiDangDieuKhien = 0;
    thoiDiemNhipTimCuoi = 0;
    thoiDiemMatKetNoi = 0;
    idChuCuChoThongBao = 0;
    coChuLai = false;
    chuLaiMatKetNoi = false;
    dungKhanCapDangKhoa = false;
    coSuKienPhienDaTrong = false;
}

KetQuaXacThuc QuanLyPhien::xacThuc(
    uint32_t idClient,
    const char *vaiTro,
    const char *maPin,
    uint32_t thoiGianHienTai) {
    KetQuaXacThuc ketQua = {false, "sai_ma_pin", VaiTro::ChuaXacThuc, idNguoiDangDieuKhien};
    int8_t viTri = timClient(idClient);
    if (viTri >= 0 && cacClient[viTri].vaiTro != VaiTro::ChuaXacThuc) {
        ketQua.ma = "da_xac_thuc";
        ketQua.vaiTroDuocCap = cacClient[viTri].vaiTro;
        return ketQua;
    }

    VaiTro vaiTroYeuCau = VaiTro::ChuaXacThuc;
    if (vaiTro != nullptr && strcmp(vaiTro, "QUAN_TRI") == 0) {
        if (maPin == nullptr || strcmp(maPin, MA_PIN_QUAN_TRI) != 0) {
            return ketQua;
        }
        vaiTroYeuCau = VaiTro::QuanTri;
    } else if (vaiTro != nullptr && strcmp(vaiTro, "DIEU_KHIEN") == 0) {
        if (maPin == nullptr || strcmp(maPin, MA_PIN_DIEU_KHIEN) != 0) {
            return ketQua;
        }
        vaiTroYeuCau = VaiTro::DieuKhien;
    } else if (vaiTro != nullptr && strcmp(vaiTro, "XEM") == 0) {
        vaiTroYeuCau = VaiTro::Xem;
    } else {
        ketQua.ma = "vai_tro_khong_hop_le";
        return ketQua;
    }

    if (viTri < 0) {
        viTri = timChoTrong();
    }
    if (viTri < 0) {
        ketQua.ma = "chi_toi_da_bon_client";
        return ketQua;
    }

    cacClient[viTri].id = idClient;
    cacClient[viTri].dangHoatDong = true;
    cacClient[viTri].vaiTro = vaiTroYeuCau;

    if (vaiTroYeuCau == VaiTro::DieuKhien && coChuLai) {
        cacClient[viTri].vaiTro = VaiTro::XemChoQuyen;
        ketQua.ma = "dang_co_nguoi_dieu_khien";
    } else if ((vaiTroYeuCau == VaiTro::DieuKhien || vaiTroYeuCau == VaiTro::QuanTri) && !coChuLai) {
        idNguoiDangDieuKhien = idClient;
        thoiDiemNhipTimCuoi = thoiGianHienTai;
        coChuLai = true;
        chuLaiMatKetNoi = false;
        ketQua.ma = "duoc_cap_quyen";
    } else {
        ketQua.ma = "da_xac_thuc";
    }

    ketQua.thanhCong = true;
    ketQua.vaiTroDuocCap = cacClient[viTri].vaiTro;
    ketQua.idNguoiDangDieuKhien = idNguoiDangDieuKhien;
    return ketQua;
}

bool QuanLyPhien::laClientDaXacThuc(uint32_t idClient) const {
    const int8_t viTri = timClient(idClient);
    return viTri >= 0 && cacClient[viTri].vaiTro != VaiTro::ChuaXacThuc;
}

bool QuanLyPhien::laQuanTri(uint32_t idClient) const {
    const int8_t viTri = timClient(idClient);
    return viTri >= 0 && cacClient[viTri].vaiTro == VaiTro::QuanTri && cacClient[viTri].dangHoatDong;
}

bool QuanLyPhien::coQuyenDieuKhien(uint32_t idClient) const {
    const int8_t viTri = timClient(idClient);
    return coChuLai && idNguoiDangDieuKhien == idClient && !chuLaiMatKetNoi &&
           !dungKhanCapDangKhoa && viTri >= 0 && cacClient[viTri].dangHoatDong;
}

bool QuanLyPhien::xuLyNhipTim(uint32_t idClient, uint32_t thoiGianHienTai) {
    if (!coChuLai || idNguoiDangDieuKhien != idClient) {
        return false;
    }
    const int8_t viTri = timClient(idClient);
    if (viTri < 0 || !cacClient[viTri].dangHoatDong) {
        return false;
    }
    thoiDiemNhipTimCuoi = thoiGianHienTai;
    chuLaiMatKetNoi = false;
    thoiDiemMatKetNoi = 0;
    return true;
}

void QuanLyPhien::xuLyNgatKetNoi(uint32_t idClient, uint32_t thoiGianHienTai) {
    const int8_t viTri = timClient(idClient);
    if (viTri < 0) {
        return;
    }
    if (coChuLai && idNguoiDangDieuKhien == idClient) {
        cacClient[viTri].dangHoatDong = false;
        chuLaiMatKetNoi = true;
        thoiDiemMatKetNoi = thoiGianHienTai;
        dungCoCau();
        return;
    }
    cacClient[viTri].id = 0;
    cacClient[viTri].vaiTro = VaiTro::ChuaXacThuc;
    cacClient[viTri].dangHoatDong = false;
}

void QuanLyPhien::capNhat(uint32_t thoiGianHienTai) {
    if (coChuLai && !chuLaiMatKetNoi &&
        static_cast<int32_t>(thoiGianHienTai - thoiDiemNhipTimCuoi) >=
            static_cast<int32_t>(THOI_GIAN_WATCHDOG_MS)) {
        chuLaiMatKetNoi = true;
        thoiDiemMatKetNoi = thoiGianHienTai;
        dungCoCau();
    }

    if (coChuLai && chuLaiMatKetNoi &&
        static_cast<int32_t>(thoiGianHienTai - thoiDiemMatKetNoi) >=
            static_cast<int32_t>(THOI_GIAN_GIAI_PHONG_PHIEN_MS)) {
        const uint32_t idChuCu = idNguoiDangDieuKhien;
        giaiPhongChuLai(idChuCu);
    }
}

bool QuanLyPhien::nhanQuyen(uint32_t idClient, const char *&maLoi) {
    const int8_t viTri = timClient(idClient);
    if (viTri < 0 || cacClient[viTri].vaiTro != VaiTro::XemChoQuyen || !cacClient[viTri].dangHoatDong) {
        maLoi = "khong_o_trang_thai_cho_quyen";
        return false;
    }
    if (dungKhanCapDangKhoa) {
        maLoi = "e_stop_dang_khoa";
        return false;
    }
    if (coChuLai) {
        maLoi = "dang_co_nguoi_dieu_khien";
        return false;
    }

    cacClient[viTri].vaiTro = VaiTro::DieuKhien;
    idNguoiDangDieuKhien = idClient;
    thoiDiemNhipTimCuoi = millis();
    chuLaiMatKetNoi = false;
    coChuLai = true;
    maLoi = "duoc_cap_quyen";
    return true;
}

bool QuanLyPhien::chiemQuyen(uint32_t idClient, uint32_t &idChuCu, const char *&maLoi) {
    if (!laQuanTri(idClient)) {
        maLoi = "khong_co_quyen_quan_tri";
        return false;
    }

    idChuCu = coChuLai ? idNguoiDangDieuKhien : 0;
    if (idChuCu == idClient) {
        maLoi = "da_co_quyen_dieu_khien";
        return true;
    }

    dungCoCau();
    if (coChuLai) {
        const int8_t viTriChuCu = timClient(idNguoiDangDieuKhien);
        if (viTriChuCu >= 0) {
            if (cacClient[viTriChuCu].dangHoatDong) {
                if (cacClient[viTriChuCu].vaiTro != VaiTro::QuanTri) {
                    cacClient[viTriChuCu].vaiTro = VaiTro::Xem;
                }
            } else {
                cacClient[viTriChuCu].id = 0;
                cacClient[viTriChuCu].vaiTro = VaiTro::ChuaXacThuc;
            }
        }
    }

    idNguoiDangDieuKhien = idClient;
    thoiDiemNhipTimCuoi = millis();
    chuLaiMatKetNoi = false;
    coChuLai = true;
    maLoi = "da_chiem_quyen";
    return true;
}

bool QuanLyPhien::thoatDieuKhien(uint32_t idClient, const char *&maLoi) {
    if (!coChuLai || idNguoiDangDieuKhien != idClient || chuLaiMatKetNoi) {
        maLoi = "khong_co_quyen_dieu_khien";
        return false;
    }

    const int8_t viTri = timClient(idClient);
    if (viTri >= 0 && cacClient[viTri].vaiTro != VaiTro::QuanTri) {
        cacClient[viTri].vaiTro = VaiTro::Xem;
    }
    dungCoCau();
    giaiPhongChuLai(idClient);
    maLoi = "phien_da_trong";
    return true;
}

bool QuanLyPhien::yeuCauDungKhanCap(uint32_t idClient, const char *&maLoi) {
    if (!laQuanTri(idClient) && (!coChuLai || idNguoiDangDieuKhien != idClient || chuLaiMatKetNoi)) {
        maLoi = "khong_co_quyen_dung_khan_cap";
        return false;
    }

    dungKhanCapDangKhoa = true;
    dungCoCau();
    maLoi = "dung_khan_cap_da_khoa";
    return true;
}

bool QuanLyPhien::moKhoaDungKhanCap(uint32_t idClient, const char *maPin, const char *&maLoi) {
    if (!laQuanTri(idClient)) {
        maLoi = "khong_co_quyen_quan_tri";
        return false;
    }
    if (maPin == nullptr || strcmp(maPin, MA_PIN_QUAN_TRI) != 0) {
        maLoi = "sai_ma_pin";
        return false;
    }

    dungKhanCapDangKhoa = false;
    maLoi = "da_mo_khoa";
    return true;
}

bool QuanLyPhien::laySuKienPhienDaTrong(uint32_t &idChuCu) {
    if (!coSuKienPhienDaTrong) {
        return false;
    }
    idChuCu = idChuCuChoThongBao;
    coSuKienPhienDaTrong = false;
    idChuCuChoThongBao = 0;
    return true;
}

bool QuanLyPhien::dangDungKhanCap() const {
    return dungKhanCapDangKhoa;
}

bool QuanLyPhien::dangMatKetNoi() const {
    return coChuLai && chuLaiMatKetNoi;
}

uint32_t QuanLyPhien::layIdNguoiDangDieuKhien() const {
    return coChuLai ? idNguoiDangDieuKhien : 0;
}

uint32_t QuanLyPhien::layIdClientDaXacThuc(uint8_t chiSo) const {
    if (chiSo >= TOI_DA_CLIENT_WEBSOCKET ||
        cacClient[chiSo].vaiTro == VaiTro::ChuaXacThuc ||
        !cacClient[chiSo].dangHoatDong) {
        return 0;
    }
    return cacClient[chiSo].id;
}

uint32_t QuanLyPhien::layMsTuNhipTimCuoi(uint32_t thoiGianHienTai) const {
    if (!coChuLai) {
        return 0;
    }
    const int32_t chenhLech = static_cast<int32_t>(thoiGianHienTai - thoiDiemNhipTimCuoi);
    return chenhLech > 0 ? static_cast<uint32_t>(chenhLech) : 0;
}

int8_t QuanLyPhien::timClient(uint32_t idClient) const {
    for (uint8_t i = 0; i < TOI_DA_CLIENT_WEBSOCKET; ++i) {
        if (cacClient[i].id == idClient && cacClient[i].vaiTro != VaiTro::ChuaXacThuc) {
            return static_cast<int8_t>(i);
        }
    }
    return -1;
}

int8_t QuanLyPhien::timChoTrong() const {
    for (uint8_t i = 0; i < TOI_DA_CLIENT_WEBSOCKET; ++i) {
        if (cacClient[i].vaiTro == VaiTro::ChuaXacThuc) {
            return static_cast<int8_t>(i);
        }
    }
    return -1;
}

void QuanLyPhien::dungCoCau() {
    dieuKhienDongCo.dungNgay();
    dieuKhienTayGap.dungTaiCho();
}

void QuanLyPhien::giaiPhongChuLai(uint32_t idChuCu) {
    const int8_t viTriChuCu = timClient(idChuCu);
    if (viTriChuCu >= 0) {
        if (cacClient[viTriChuCu].dangHoatDong) {
            if (cacClient[viTriChuCu].vaiTro != VaiTro::QuanTri) {
                cacClient[viTriChuCu].vaiTro = VaiTro::Xem;
            }
        } else {
            cacClient[viTriChuCu].id = 0;
            cacClient[viTriChuCu].vaiTro = VaiTro::ChuaXacThuc;
        }
    }
    idNguoiDangDieuKhien = 0;
    thoiDiemNhipTimCuoi = 0;
    thoiDiemMatKetNoi = 0;
    coChuLai = false;
    chuLaiMatKetNoi = false;
    idChuCuChoThongBao = idChuCu;
    coSuKienPhienDaTrong = true;
}
