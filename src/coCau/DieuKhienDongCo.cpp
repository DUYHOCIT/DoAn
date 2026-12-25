#include "DieuKhienDongCo.h"

#include <math.h>

#include "CauHinhPhanCung.h"

DieuKhienDongCo::DieuKhienDongCo()
    : tocDoTraiMucTieu(0.0f),
      tocDoPhaiMucTieu(0.0f),
      tocDoTraiHienTai(0.0f),
      tocDoPhaiHienTai(0.0f),
      heSoCanBangTrai(1.0f),
      heSoCanBangPhai(1.0f),
      gaHienTai(0),
      laiHienTai(0),
      xoayHienTai(0),
      capSoHienTai(2),
      pwmTraiHienTai(0),
      pwmPhaiHienTai(0),
      thoiDiemCapNhatCuoi(0) {
}

bool DieuKhienDongCo::khoiTao() {
    pinMode(CHAN_AIN1, OUTPUT);
    pinMode(CHAN_AIN2, OUTPUT);
    pinMode(CHAN_BIN1, OUTPUT);
    pinMode(CHAN_BIN2, OUTPUT);
    digitalWrite(CHAN_AIN1, LOW);
    digitalWrite(CHAN_AIN2, LOW);
    digitalWrite(CHAN_BIN1, LOW);
    digitalWrite(CHAN_BIN2, LOW);

    const double tanSoTrai = ledcSetup(KENH_PWM_TRAI, TAN_SO_PWM_DONG_CO, DO_PHAN_GIAI_PWM);
    const double tanSoPhai = ledcSetup(KENH_PWM_PHAI, TAN_SO_PWM_DONG_CO, DO_PHAN_GIAI_PWM);
    if (tanSoTrai <= 0.0 || tanSoPhai <= 0.0) {
        return false;
    }

    ledcAttachPin(CHAN_PWMA, KENH_PWM_TRAI);
    ledcAttachPin(CHAN_PWMB, KENH_PWM_PHAI);
    ledcWrite(KENH_PWM_TRAI, 0);
    ledcWrite(KENH_PWM_PHAI, 0);
    thoiDiemCapNhatCuoi = millis();
    return true;
}

void DieuKhienDongCo::datLenh(int16_t ga, int16_t lai, int16_t xoay, uint8_t capSo) {
    gaHienTai = constrain(ga, -100, 100);
    laiHienTai = constrain(lai, -100, 100);
    xoayHienTai = constrain(xoay, -100, 100);
    capSoHienTai = capSo >= 1 && capSo <= 3 ? capSo : 2;

    float tocDoTrai = 0.0f;
    float tocDoPhai = 0.0f;
    if (abs(xoayHienTai) > VUNG_CHET) {
        tocDoTrai = static_cast<float>(xoayHienTai) * HE_SO_XOAY_TAI_CHO;
        tocDoPhai = -static_cast<float>(xoayHienTai) * HE_SO_XOAY_TAI_CHO;
    } else if (abs(gaHienTai) > VUNG_CHET) {
        if (laiHienTai > VUNG_CHET) {
            tocDoTrai = static_cast<float>(gaHienTai);
            tocDoPhai = static_cast<float>(gaHienTai) * (1.0f - static_cast<float>(laiHienTai) / 100.0f);
        } else if (laiHienTai < -VUNG_CHET) {
            tocDoPhai = static_cast<float>(gaHienTai);
            tocDoTrai = static_cast<float>(gaHienTai) * (1.0f - static_cast<float>(abs(laiHienTai)) / 100.0f);
        } else {
            tocDoTrai = static_cast<float>(gaHienTai);
            tocDoPhai = static_cast<float>(gaHienTai);
        }
    }

    const float heSoCapSo = tinhHeSoCapSo(capSoHienTai);
    tocDoTraiMucTieu = constrain(tocDoTrai * heSoCapSo * heSoCanBangTrai, -100.0f, 100.0f);
    tocDoPhaiMucTieu = constrain(tocDoPhai * heSoCapSo * heSoCanBangPhai, -100.0f, 100.0f);
}

bool DieuKhienDongCo::datHeSoCanBang(float trai, float phai) {
    if (!isfinite(trai) || !isfinite(phai) ||
        trai < HE_SO_CAN_BANG_TOI_THIEU || trai > HE_SO_CAN_BANG_TOI_DA ||
        phai < HE_SO_CAN_BANG_TOI_THIEU || phai > HE_SO_CAN_BANG_TOI_DA) {
        return false;
    }

    heSoCanBangTrai = trai;
    heSoCanBangPhai = phai;
    datLenh(gaHienTai, laiHienTai, xoayHienTai, capSoHienTai);
    return true;
}

void DieuKhienDongCo::capNhat(uint32_t thoiGianHienTai) {
    if (static_cast<uint32_t>(thoiGianHienTai - thoiDiemCapNhatCuoi) < CHU_KY_DIEU_KHIEN_MS) {
        return;
    }
    thoiDiemCapNhatCuoi = thoiGianHienTai;

    tocDoTraiHienTai = lamMuot(tocDoTraiHienTai, tocDoTraiMucTieu);
    tocDoPhaiHienTai = lamMuot(tocDoPhaiHienTai, tocDoPhaiMucTieu);

    capNhatMotDongCo(tocDoTraiHienTai, CHAN_AIN1, CHAN_AIN2, KENH_PWM_TRAI, pwmTraiHienTai);
    capNhatMotDongCo(tocDoPhaiHienTai, CHAN_BIN1, CHAN_BIN2, KENH_PWM_PHAI, pwmPhaiHienTai);
}

void DieuKhienDongCo::dungNgay() {
    tocDoTraiMucTieu = 0.0f;
    tocDoPhaiMucTieu = 0.0f;
    tocDoTraiHienTai = 0.0f;
    tocDoPhaiHienTai = 0.0f;
    gaHienTai = 0;
    laiHienTai = 0;
    xoayHienTai = 0;
    pwmTraiHienTai = 0;
    pwmPhaiHienTai = 0;
    digitalWrite(CHAN_AIN1, LOW);
    digitalWrite(CHAN_AIN2, LOW);
    digitalWrite(CHAN_BIN1, LOW);
    digitalWrite(CHAN_BIN2, LOW);
    ledcWrite(KENH_PWM_TRAI, 0);
    ledcWrite(KENH_PWM_PHAI, 0);
}

float DieuKhienDongCo::layTocDoTrai() const {
    return tocDoTraiHienTai;
}

float DieuKhienDongCo::layTocDoPhai() const {
    return tocDoPhaiHienTai;
}

int16_t DieuKhienDongCo::layGa() const {
    return gaHienTai;
}

int16_t DieuKhienDongCo::layLai() const {
    return laiHienTai;
}

int16_t DieuKhienDongCo::layXoay() const {
    return xoayHienTai;
}

uint8_t DieuKhienDongCo::layPwmTrai() const {
    return pwmTraiHienTai;
}

uint8_t DieuKhienDongCo::layPwmPhai() const {
    return pwmPhaiHienTai;
}

uint8_t DieuKhienDongCo::layCapSo() const {
    return capSoHienTai;
}

float DieuKhienDongCo::layHeSoCanBangTrai() const {
    return heSoCanBangTrai;
}

float DieuKhienDongCo::layHeSoCanBangPhai() const {
    return heSoCanBangPhai;
}

float DieuKhienDongCo::tinhHeSoCapSo(uint8_t capSo) const {
    if (capSo == 1) {
        return static_cast<float>(SO_1_CHAM) / 100.0f;
    }
    if (capSo == 3) {
        return static_cast<float>(SO_3_NHANH) / 100.0f;
    }
    return static_cast<float>(SO_2_CHUAN) / 100.0f;
}

float DieuKhienDongCo::lamMuot(float hienTai, float mucTieu) const {
    const float buoc = static_cast<float>(BUOC_TOC_DO_RAMP_MOI_CHU_KY);
    const float saiLech = mucTieu - hienTai;
    if (fabsf(saiLech) <= buoc) {
        return mucTieu;
    }
    return hienTai + copysignf(buoc, saiLech);
}

void DieuKhienDongCo::capNhatMotDongCo(
    float tocDo,
    uint8_t chanChieuMot,
    uint8_t chanChieuHai,
    uint8_t kenhPwm,
    uint8_t &pwmHienTai) {
    if (fabsf(tocDo) < 0.5f) {
        digitalWrite(chanChieuMot, LOW);
        digitalWrite(chanChieuHai, LOW);
        ledcWrite(kenhPwm, 0);
        pwmHienTai = 0;
        return;
    }

    if (tocDo > 0.0f) {
        digitalWrite(chanChieuMot, HIGH);
        digitalWrite(chanChieuHai, LOW);
    } else {
        digitalWrite(chanChieuMot, LOW);
        digitalWrite(chanChieuHai, HIGH);
    }

    const float pwmChuaLamTron = PWM_TOI_THIEU +
                                  (PWM_TOI_DA - PWM_TOI_THIEU) * fabsf(tocDo) / 100.0f;
    const uint8_t pwm = static_cast<uint8_t>(
        constrain(lroundf(pwmChuaLamTron), static_cast<long>(PWM_TOI_THIEU), static_cast<long>(PWM_TOI_DA)));
    ledcWrite(kenhPwm, pwm);
    pwmHienTai = pwm;
}
