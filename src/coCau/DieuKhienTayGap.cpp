#include "DieuKhienTayGap.h"

#include <math.h>

#include "CauHinhPhanCung.h"

DieuKhienTayGap::DieuKhienTayGap()
    : gocServoHienTai(GOC_KHOI_DONG_TAY_GAP),
      gocKepAnToan(GOC_KEP_AN_TOAN),
      gocMoAnToan(GOC_MO_AN_TOAN),
      vanTocGap(0),
      thoiDiemCapNhatCuoi(0),
      daKhoiTao(false) {
}

bool DieuKhienTayGap::khoiTao() {
    ESP32PWM::allocateTimer(TIMER_PWM_SERVO);
    servo.setPeriodHertz(TAN_SO_SERVO_HZ);
    servo.attach(CHAN_SERVO, XUNG_SERVO_TOI_THIEU_US, XUNG_SERVO_TOI_DA_US);
    if (!servo.attached()) {
        return false;
    }
    gocServoHienTai = constrain(gocServoHienTai, gocKepAnToan, gocMoAnToan);
    servo.writeMicroseconds(doiGocSangXung(gocServoHienTai));
    thoiDiemCapNhatCuoi = millis();
    daKhoiTao = true;
    return true;
}

void DieuKhienTayGap::datVanToc(int16_t vanToc) {
    vanTocGap = constrain(vanToc, -100, 100);
    if (abs(vanTocGap) <= VUNG_CHET_TAY_GAP) {
        vanTocGap = 0;
    }
    if (DAO_CHIEU_TAY_GAP) {
        vanTocGap = -vanTocGap;
    }
}

void DieuKhienTayGap::dungTaiCho() {
    vanTocGap = 0;
}

bool DieuKhienTayGap::datGioiHanGoc(float gocKep, float gocMo) {
    if (!isfinite(gocKep) || !isfinite(gocMo) ||
        gocKep < GOC_KEP_AN_TOAN || gocKep > GOC_MO_AN_TOAN ||
        gocMo > GOC_MO_AN_TOAN || gocMo < GOC_KEP_AN_TOAN ||
        gocKep >= gocMo ||
        gocServoHienTai < gocKep || gocServoHienTai > gocMo) {
        return false;
    }

    gocKepAnToan = gocKep;
    gocMoAnToan = gocMo;
    return true;
}

void DieuKhienTayGap::capNhat(uint32_t thoiGianHienTai) {
    if (static_cast<uint32_t>(thoiGianHienTai - thoiDiemCapNhatCuoi) < CHU_KY_DIEU_KHIEN_MS) {
        return;
    }
    thoiDiemCapNhatCuoi = thoiGianHienTai;

    if (vanTocGap != 0) {
        const float tyLe = static_cast<float>(vanTocGap) / 100.0f;
        float tocDoGoc = tyLe * fabsf(tyLe) * TOC_DO_GAP_TOI_DA;
        if (fabsf(tocDoGoc) < TOC_DO_GAP_TOI_THIEU) {
            tocDoGoc = copysignf(TOC_DO_GAP_TOI_THIEU, tocDoGoc);
        }
        const float gocMoi = gocServoHienTai + tocDoGoc * 0.02f;
        const float gocGioiHan = constrain(gocMoi, gocKepAnToan, gocMoAnToan);
        if (gocGioiHan == gocServoHienTai) {
            vanTocGap = 0;
        }
        gocServoHienTai = gocGioiHan;
    }

    if (daKhoiTao) {
        servo.writeMicroseconds(doiGocSangXung(gocServoHienTai));
    }
}

float DieuKhienTayGap::layGocHienTai() const {
    return gocServoHienTai;
}

int16_t DieuKhienTayGap::layVanToc() const {
    return vanTocGap;
}

float DieuKhienTayGap::layGocKep() const {
    return gocKepAnToan;
}

float DieuKhienTayGap::layGocMo() const {
    return gocMoAnToan;
}

uint16_t DieuKhienTayGap::doiGocSangXung(float goc) const {
    const float xung = XUNG_SERVO_TOI_THIEU_US +
                       (constrain(goc, 0.0f, 180.0f) / 180.0f) *
                           (XUNG_SERVO_TOI_DA_US - XUNG_SERVO_TOI_THIEU_US);
    return static_cast<uint16_t>(lroundf(xung));
}
