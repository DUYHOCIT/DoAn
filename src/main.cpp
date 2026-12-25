#include <Arduino.h>
#include <esp_system.h>

#include "CauHinhPhanCung.h"
#include "coCau/DieuKhienDongCo.h"
#include "coCau/DieuKhienTayGap.h"
#include "mang/MayChuWeb.h"
#include "mang/QuanLyMang.h"
#include "nghiepVu/QuanLyPhien.h"
#include "nghiepVu/XuLyGiaoThuc.h"
#include "luuTru/QuanLyLogSd.h"

DieuKhienDongCo dieuKhienDongCo;
DieuKhienTayGap dieuKhienTayGap;
QuanLyLogSd quanLyLogSd;
QuanLyPhien quanLyPhien(dieuKhienDongCo, dieuKhienTayGap, quanLyLogSd);
MayChuWeb mayChuWeb;
XuLyGiaoThuc xuLyGiaoThuc(
    dieuKhienDongCo, dieuKhienTayGap, quanLyPhien, quanLyLogSd, mayChuWeb);
QuanLyMang quanLyMang;

void setup() {
    Serial.begin(115200);
    Serial.println();
    const esp_reset_reason_t lyDoReset = esp_reset_reason();
    const char *moTaReset =
        lyDoReset == ESP_RST_POWERON ? "POWERON" :
        lyDoReset == ESP_RST_SW ? "SW_RESET" :
        lyDoReset == ESP_RST_PANIC ? "PANIC" :
        lyDoReset == ESP_RST_INT_WDT ? "INT_WDT" :
        lyDoReset == ESP_RST_TASK_WDT ? "TASK_WDT" :
        lyDoReset == ESP_RST_BROWNOUT ? "BROWNOUT" :
        lyDoReset == ESP_RST_DEEPSLEEP ? "DEEPSLEEP" : "RESET_KHAC";
    Serial.printf("Ly do reset: %s\n", moTaReset);
    Serial.println("Robot mini: khởi động firmware.");

    quanLyPhien.khoiTao();
    const bool tayGapSanSang = dieuKhienTayGap.khoiTao();
    const bool dongCoSanSang = dieuKhienDongCo.khoiTao();
    const bool theSdSanSang = quanLyLogSd.khoiTao();
    mayChuWeb.datQuanLyLogSd(quanLyLogSd);
    mayChuWeb.datBoXuLy(xuLyGiaoThuc);
    quanLyMang.khoiTao();
    const bool mayChuSanSang = mayChuWeb.khoiTao();
    const bool heThongSanSang = tayGapSanSang && dongCoSanSang && mayChuSanSang;
    xuLyGiaoThuc.khoiTao(heThongSanSang);
    char chiTietKhoiDong[72];
    snprintf(chiTietKhoiDong, sizeof(chiTietKhoiDong),
             "servo_%s_motor_%s_littlefs_%s_sd_%s",
             tayGapSanSang ? "OK" : "LOI",
             dongCoSanSang ? "OK" : "LOI",
             mayChuWeb.littleFsSanSang() ? "OK" : "LOI",
             theSdSanSang ? "OK" : "LOI");
    quanLyLogSd.ghiSuKien("HE_THONG", "THONG_TIN", "KHOI_DONG",
                          0, "", "", chiTietKhoiDong);
    if (!tayGapSanSang || !dongCoSanSang || !mayChuWeb.littleFsSanSang() ||
        quanLyMang.layCheDoMang() == "AP_LOI") {
        quanLyLogSd.ghiSuCo("NGHIEM_TRONG", "LOI_KHOI_TAO", "KHOI_DONG",
            0, "", "", chiTietKhoiDong, dieuKhienDongCo.layGa(),
            dieuKhienDongCo.layLai(), dieuKhienDongCo.layXoay(),
            dieuKhienDongCo.layTocDoTrai(), dieuKhienDongCo.layTocDoPhai(),
            dieuKhienDongCo.layPwmTrai(), dieuKhienDongCo.layPwmPhai(),
            dieuKhienTayGap.layGocHienTai(), dieuKhienTayGap.layVanToc(),
            dieuKhienDongCo.layCapSo(), quanLyPhien.dangDungKhanCap(), 0,
            quanLyMang.layCheDoMang().c_str());
    }

    Serial.printf("Tay gắp: %s, động cơ: %s, LittleFS chỉ đọc: %s\n",
                  tayGapSanSang ? "sẵn sàng" : "lỗi khởi tạo",
                  dongCoSanSang ? "sẵn sàng" : "lỗi khởi tạo",
                  mayChuWeb.littleFsSanSang() ? "sẵn sàng" : "không mount được");
    bool sdSanSang = false;
    char trangThaiSd[16];
    uint32_t sdConTrongMb = 0;
    quanLyLogSd.layTrangThai(sdSanSang, trangThaiSd, sizeof(trangThaiSd), sdConTrongMb);
    Serial.printf("Thẻ SD: %s (%s), loại: %s, trống: %lu MB, phiên: %s\n",
                  sdSanSang ? "đã mount" : "không sẵn sàng",
                  trangThaiSd, quanLyLogSd.layLoaiThe(),
                  static_cast<unsigned long>(sdConTrongMb),
                  quanLyLogSd.layPhienHienTai());
    Serial.printf("Servo SG90 GPIO%d: %s; TB6612FNG: %s; LittleFS: %s (chỉ đọc)\n",
                  CHAN_SERVO, tayGapSanSang ? "sẵn sàng" : "lỗi khởi tạo",
                  dongCoSanSang ? "sẵn sàng" : "lỗi khởi tạo",
                  mayChuWeb.littleFsSanSang() ? "đã mount" : "không mount được");
    Serial.printf("Wi-Fi AP: %s; web: %s\n", TEN_WIFI_AP,
                  mayChuSanSang ? "sẵn sàng" : "lỗi khởi tạo");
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
