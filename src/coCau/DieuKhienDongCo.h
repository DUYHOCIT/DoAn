#ifndef DIEU_KHIEN_DONG_CO_H
#define DIEU_KHIEN_DONG_CO_H

#include <Arduino.h>

class DieuKhienDongCo {
public:
    DieuKhienDongCo();

    bool khoiTao();
    void datLenh(int16_t ga, int16_t lai, int16_t xoay, uint8_t capSo);
    bool datHeSoCanBang(float trai, float phai);
    void capNhat(uint32_t thoiGianHienTai);
    void dungNgay();

    float layTocDoTrai() const;
    float layTocDoPhai() const;
    int16_t layGa() const;
    int16_t layLai() const;
    int16_t layXoay() const;
    uint8_t layPwmTrai() const;
    uint8_t layPwmPhai() const;
    uint8_t layCapSo() const;
    float layHeSoCanBangTrai() const;
    float layHeSoCanBangPhai() const;

private:
    float tinhHeSoCapSo(uint8_t capSo) const;
    float lamMuot(float hienTai, float mucTieu) const;
    void capNhatMotDongCo(float tocDo, uint8_t chanChieuMot, uint8_t chanChieuHai, uint8_t kenhPwm, uint8_t &pwmHienTai);

    float tocDoTraiMucTieu;
    float tocDoPhaiMucTieu;
    float tocDoTraiHienTai;
    float tocDoPhaiHienTai;
    float heSoCanBangTrai;
    float heSoCanBangPhai;
    int16_t gaHienTai;
    int16_t laiHienTai;
    int16_t xoayHienTai;
    uint8_t capSoHienTai;
    uint8_t pwmTraiHienTai;
    uint8_t pwmPhaiHienTai;
    uint32_t thoiDiemCapNhatCuoi;
};

#endif
