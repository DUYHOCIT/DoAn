#ifndef XU_LY_GIAO_THUC_H
#define XU_LY_GIAO_THUC_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <freertos/portmacro.h>

#include "CauHinhPhanCung.h"
#include "../coCau/DieuKhienDongCo.h"
#include "../coCau/DieuKhienTayGap.h"
#include "../luuTru/QuanLyLogSd.h"
#include "QuanLyPhien.h"

class MayChuWeb;

class XuLyGiaoThuc {
public:
    XuLyGiaoThuc(
        DieuKhienDongCo &dieuKhienDongCo,
        DieuKhienTayGap &dieuKhienTayGap,
        QuanLyPhien &quanLyPhien,
        QuanLyLogSd &quanLyLogSd,
        MayChuWeb &mayChuWeb);

    void khoiTao(bool heThongSanSang);
    void xuLyKetNoi(uint32_t idClient, const char *ip);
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
    const char *layIpClient(uint32_t idClient) const;
    void themTrangThai(JsonDocument &taiLieu, uint32_t thoiGianHienTai) const;

    DieuKhienDongCo &dieuKhienDongCo;
    DieuKhienTayGap &dieuKhienTayGap;
    QuanLyPhien &quanLyPhien;
    QuanLyLogSd &quanLyLogSd;
    MayChuWeb &mayChuWeb;
    bool heThongSanSang;
    uint32_t thoiDiemTrangThaiCuoi;
    String cheDoMang;
    uint32_t cacIdClient[TOI_DA_CLIENT_WEBSOCKET];
    char cacDiaChiIp[TOI_DA_CLIENT_WEBSOCKET][16];
    char hanhDongDongCo[16];
    uint32_t thoiDiemGhiHanhDong;
    uint32_t thoiDiemGhiLoi;
    uint8_t capSoDaGhi;
    float gocGapBatDauLog;
    int16_t vanTocGapDaGhi;
    mutable portMUX_TYPE khoaTrangThai = portMUX_INITIALIZER_UNLOCKED;
    char trangThaiDaDongBo[640];
};

#endif
