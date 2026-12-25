#ifndef QUAN_LY_LOG_SD_H
#define QUAN_LY_LOG_SD_H

#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>

enum class NhomLogSd : uint8_t {
    SuKien,
    DieuKhien
};

struct BanGhiLogSd {
    NhomLogSd nhom;
    uint32_t uptimeMs;
    uint32_t idClient;
    char nhomSuKien[16];
    char muc[16];
    char suKien[24];
    char ip[16];
    char vaiTro[16];
    char chiTiet[72];
    int16_t ga;
    int16_t lai;
    int16_t xoay;
    uint8_t capSo;
    float gocServo;
};

class QuanLyLogSd {
public:
    QuanLyLogSd();

    bool khoiTao();
    void ghiSuKien(
        const char *nhomSuKien,
        const char *muc,
        const char *suKien,
        uint32_t idClient = 0,
        const char *ip = "",
        const char *vaiTro = "",
        const char *chiTiet = "");
    void ghiSuCo(
        const char *muc,
        const char *suKien,
        const char *trangThai,
        uint32_t idClient,
        const char *ip,
        const char *vaiTro,
        const char *chiTiet,
        int16_t ga,
        int16_t lai,
        int16_t xoay,
        float tocDoTrai,
        float tocDoPhai,
        uint8_t pwmTrai,
        uint8_t pwmPhai,
        float gocServo,
        int16_t vanTocGap,
        uint8_t capSo,
        bool dungKhanCap,
        uint32_t msNhipTim,
        const char *cheDoMang);
    void ghiDongCo(
        const char *muc, const char *suKien, uint32_t idClient,
        const char *ip, int16_t ga, int16_t lai, int16_t xoay,
        float gocServo, uint8_t capSo, const char *chiTiet);
    void ghiTayGap(
        const char *muc, const char *suKien, uint32_t idClient,
        const char *ip, float gocServo, const char *chiTiet);
    void datDongBoThoiGian(uint32_t epochSec, int16_t muiGioPhut);
    void layTrangThai(
        bool &sanSang, char *trangThai, size_t kichThuoc,
        uint32_t &conTrongMb) const;
    uint32_t soBanGhiDaGhi() const;
    uint32_t soBanGhiBiBoQua() const;
    const char *layPhienHienTai() const;
    const char *layLoaiThe() const;
    uint32_t layDungLuongTongMb() const;
    void phucVuThongTin(AsyncWebServerRequest *yeuCau);
    void phucVuPhien(AsyncWebServerRequest *yeuCau);
    void phucVuXem(AsyncWebServerRequest *yeuCau);
    void phucVuTai(AsyncWebServerRequest *yeuCau);
    void phucVuXoaPhien(AsyncWebServerRequest *yeuCau);

private:
    static void tacVu(void *doiSo);
    void chayTacVu();
    bool thuMount();
    bool taoPhienMoi();
    bool ghiLo(BanGhiLogSd *cacBanGhi, uint8_t soLuong);
    bool ghiMotBan(File &tep, BanGhiLogSd &banGhi, uint32_t &kichThuocTep);
    bool damBaoTep(NhomLogSd nhom, char *duongDan, size_t kichThuoc);
    bool ghiDong(const char *duongDan, const char *header, const char *dong);
    void capNhatDungLuong();
    bool donDepNeuCan();
    uint64_t tinhDungLuongLog();
    bool xoaPhienLog(const char *duongDan);
    bool xoaTepLogCuNhat();
    void layThoiGian(uint32_t uptimeMs, char *ketQua, size_t kichThuoc) const;
    static void lamSach(char *chuoi);
    static const char *layTenNhom(NhomLogSd nhom);
    static const char *layHeader(NhomLogSd nhom);
    bool xacThucAdmin(AsyncWebServerRequest *yeuCau) const;
    static bool laTenPhienHopLe(const String &ten);
    static bool tachDongCsv(char *dong, char **cot, uint8_t &soCot, uint8_t toiDaCot);

    QueueHandle_t hangDoi;
    SemaphoreHandle_t mutexSd;
    mutable portMUX_TYPE spinTrangThaiSd;
    volatile bool sdSanSang;
    volatile uint32_t tongBanGhiDaGhi;
    volatile uint32_t tongBanGhiBiBoQua;
    char trangThaiSd[16];
    char phienHienTai[20];
    char loaiThe[12];
    uint32_t epochDongBo;
    uint32_t uptimeDongBo;
    int16_t muiGioPhut;
    uint32_t thoiDiemMountLai;
    uint32_t dungLuongConTrongMb;
    uint32_t dungLuongTongMb;
    uint32_t chiSoTep[2];
    uint32_t kichThuocTepHienTai[2];
    uint8_t boDemDoc[512];
    uint8_t soLoiGhiLienTiep;
    bool coBanGhiBiBoQua;
    bool sdDay;
    uint32_t thoiDiemDonDepCuoi;
};

#endif
