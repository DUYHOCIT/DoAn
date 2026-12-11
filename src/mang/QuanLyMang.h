#ifndef QUAN_LY_MANG_H
#define QUAN_LY_MANG_H

#include <Arduino.h>
#include <DNSServer.h>

class QuanLyMang {
public:
    QuanLyMang();

    void khoiTao();
    void capNhat();
    const String &layCheDoMang() const;

private:
    void batMdns();
    void batDiemTruyCap();
    void capNhatTrangThaiWifi();

    DNSServer mayChuDns;
    bool dnsSanSang;
    bool daKhoiDongMdns;
    bool daInTrangThaiMang;
    bool dangChoSta;
    uint32_t thoiDiemBatDauSta;
    String cheDoMang;
};

#endif
