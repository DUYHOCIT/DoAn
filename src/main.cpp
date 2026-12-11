#include <Arduino.h>

#include "CauHinhPhanCung.h"
#include "coCau/DieuKhienDongCo.h"
#include "coCau/DieuKhienTayGap.h"
#include "mang/MayChuWeb.h"
#include "mang/QuanLyMang.h"
#include "nghiepVu/QuanLyPhien.h"
#include "nghiepVu/XuLyGiaoThuc.h"

DieuKhienDongCo dieuKhienDongCo;
DieuKhienTayGap dieuKhienTayGap;
QuanLyPhien quanLyPhien(dieuKhienDongCo, dieuKhienTayGap);
MayChuWeb mayChuWeb;
XuLyGiaoThuc xuLyGiaoThuc(dieuKhienDongCo, dieuKhienTayGap, quanLyPhien, mayChuWeb);
QuanLyMang quanLyMang;

void setup() {
    Serial.begin(115200);
    Serial.println();
    Serial.println("Robot mini: khởi động firmware.");

    quanLyPhien.khoiTao();
    const bool tayGapSanSang = dieuKhienTayGap.khoiTao();
    const bool dongCoSanSang = dieuKhienDongCo.khoiTao();
    mayChuWeb.datBoXuLy(xuLyGiaoThuc);
    quanLyMang.khoiTao();
    const bool mayChuSanSang = mayChuWeb.khoiTao();
    const bool heThongSanSang = tayGapSanSang && dongCoSanSang && mayChuSanSang;
    xuLyGiaoThuc.khoiTao(heThongSanSang);

    Serial.printf("Tay gắp: %s, động cơ: %s, LittleFS chỉ đọc: %s\n",
                  tayGapSanSang ? "sẵn sàng" : "lỗi khởi tạo",
                  dongCoSanSang ? "sẵn sàng" : "lỗi khởi tạo",
                  mayChuWeb.littleFsSanSang() ? "sẵn sàng" : "không mount được");
    Serial.printf("Máy chủ Web: %s, firmware: %s\n",
                  mayChuSanSang ? "sẵn sàng" : "lỗi khởi tạo",
                  heThongSanSang ? "sẵn sàng" : "khóa điều khiển do lỗi khởi tạo");
}

void loop() {
    quanLyMang.capNhat();
    mayChuWeb.capNhat();

    const uint32_t thoiGianHienTai = millis();
    quanLyPhien.capNhat(thoiGianHienTai);
    dieuKhienDongCo.capNhat(thoiGianHienTai);
    dieuKhienTayGap.capNhat(thoiGianHienTai);
    xuLyGiaoThuc.capNhat(thoiGianHienTai, quanLyMang.layCheDoMang());
}
