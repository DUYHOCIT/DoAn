#ifndef DIEU_KHIEN_TAY_GAP_H
#define DIEU_KHIEN_TAY_GAP_H

#include <Arduino.h>
#include <ESP32Servo.h>

class DieuKhienTayGap {
public:
    DieuKhienTayGap();

    bool khoiTao();
    void datVanToc(int16_t vanTocGap);
    void dungTaiCho();
    bool datGioiHanGoc(float gocKep, float gocMo);
    void capNhat(uint32_t thoiGianHienTai);

    float layGocHienTai() const;
    int16_t layVanToc() const;
    float layGocKep() const;
    float layGocMo() const;

private:
    uint16_t doiGocSangXung(float goc) const;

    Servo servo;
    float gocServoHienTai;
    float gocKepAnToan;
    float gocMoAnToan;
    int16_t vanTocGap;
    uint32_t thoiDiemCapNhatCuoi;
    bool daKhoiTao;
};

#endif
