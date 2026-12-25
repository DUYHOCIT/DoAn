#ifndef QUAN_LY_PHIEN_H
#define QUAN_LY_PHIEN_H

#include <Arduino.h>

#include "../coCau/DieuKhienDongCo.h"
#include "../coCau/DieuKhienTayGap.h"
#include "../luuTru/QuanLyLogSd.h"

enum class VaiTro {
    ChuaXacThuc,
    QuanTri,
    DieuKhien,
    Xem,
    XemChoQuyen
};

struct KetQuaXacThuc {
    bool thanhCong;
    const char *ma;
    VaiTro vaiTroDuocCap;
    uint32_t idNguoiDangDieuKhien;
};

class QuanLyPhien {
public:
    QuanLyPhien(
        DieuKhienDongCo &dieuKhienDongCo,
        DieuKhienTayGap &dieuKhienTayGap,
        QuanLyLogSd &quanLyLogSd);

    void khoiTao();
    KetQuaXacThuc xacThuc(uint32_t idClient, const char *vaiTro, const char *maPin, uint32_t thoiGianHienTai);
    bool laClientDaXacThuc(uint32_t idClient) const;
    bool laQuanTri(uint32_t idClient) const;
    bool coQuyenDieuKhien(uint32_t idClient) const;
    bool xuLyNhipTim(uint32_t idClient, uint32_t thoiGianHienTai);
    void xuLyNgatKetNoi(uint32_t idClient, uint32_t thoiGianHienTai);
    void capNhat(uint32_t thoiGianHienTai);
    bool nhanQuyen(uint32_t idClient, const char *&maLoi);
    bool chiemQuyen(uint32_t idClient, uint32_t &idChuCu, const char *&maLoi);
    bool thoatDieuKhien(uint32_t idClient, const char *&maLoi);
    bool yeuCauDungKhanCap(uint32_t idClient, const char *&maLoi);
    bool moKhoaDungKhanCap(uint32_t idClient, const char *maPin, const char *&maLoi);
    bool laySuKienPhienDaTrong(uint32_t &idChuCu);

    bool dangDungKhanCap() const;
    bool dangMatKetNoi() const;
    uint32_t layIdNguoiDangDieuKhien() const;
    uint32_t layIdClientDaXacThuc(uint8_t chiSo) const;
    uint32_t layMsTuNhipTimCuoi(uint32_t thoiGianHienTai) const;

private:
    struct PhienClient {
        uint32_t id;
        VaiTro vaiTro;
        bool dangHoatDong;
    };

    int8_t timClient(uint32_t idClient) const;
    int8_t timChoTrong() const;
    void dungCoCau(const char *nguyenNhan);
    void giaiPhongChuLai(uint32_t idChuCu);

    DieuKhienDongCo &dieuKhienDongCo;
    DieuKhienTayGap &dieuKhienTayGap;
    QuanLyLogSd &quanLyLogSd;
    PhienClient cacClient[4];
    uint32_t idNguoiDangDieuKhien;
    uint32_t thoiDiemNhipTimCuoi;
    uint32_t thoiDiemMatKetNoi;
    uint32_t idChuCuChoThongBao;
    bool coChuLai;
    bool chuLaiMatKetNoi;
    bool dungKhanCapDangKhoa;
    bool coSuKienPhienDaTrong;
};

#endif
