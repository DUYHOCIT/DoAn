#ifndef XU_LY_GIAO_THUC_H
#define XU_LY_GIAO_THUC_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <freertos/portmacro.h>

#include "../coCau/DieuKhienDongCo.h"
#include "../coCau/DieuKhienTayGap.h"
#include "QuanLyPhien.h"

class MayChuWeb;

class XuLyGiaoThuc {
public:
    XuLyGiaoThuc(
        DieuKhienDongCo &dieuKhienDongCo,
        DieuKhienTayGap &dieuKhienTayGap,
        QuanLyPhien &quanLyPhien,
        MayChuWeb &mayChuWeb);

    void khoiTao(bool heThongSanSang);
    void xuLyGoi(uint32_t idClient, const char *duLieu);
    void xuLyNgatKetNoi(uint32_t idClient, uint32_t thoiGianHienTai);
    void capNhat(uint32_t thoiGianHienTai, const String &cheDoMangHienTai);
    String taoJsonTrangThaiRest() const;

private:
    void guiLoi(uint32_t idClient, const char *ma, const char *thongDiep);
    void guiThongBao(uint32_t idClient, const char *ma, const char *thongDiep);
    void phatThongBaoChoClientKhac(uint32_t idBoQua, const char *ma, const char *thongDiep);
    void guiKetQuaXacThuc(uint32_t idClient, const KetQuaXacThuc &ketQua);
    void phatTrangThai(uint32_t thoiGianHienTai);
    void phatSuKienPhienTrong();
    const char *layChuoiTrangThai() const;
    void themTrangThai(JsonDocument &taiLieu, uint32_t thoiGianHienTai) const;

    DieuKhienDongCo &dieuKhienDongCo;
    DieuKhienTayGap &dieuKhienTayGap;
    QuanLyPhien &quanLyPhien;
    MayChuWeb &mayChuWeb;
    bool heThongSanSang;
    uint32_t thoiDiemTrangThaiCuoi;
    String cheDoMang;
    mutable portMUX_TYPE khoaTrangThai = portMUX_INITIALIZER_UNLOCKED;
    char trangThaiDaDongBo[768];
};

#endif
