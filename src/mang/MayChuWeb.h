#ifndef MAY_CHU_WEB_H
#define MAY_CHU_WEB_H

#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <freertos/queue.h>

#include "CauHinhPhanCung.h"

class XuLyGiaoThuc;
class QuanLyLogSd;

class MayChuWeb {
public:
    MayChuWeb();

    void datBoXuLy(XuLyGiaoThuc &boXuLy);
    void datQuanLyLogSd(QuanLyLogSd &boQuanLy);
    bool khoiTao();
    void capNhat();
    bool littleFsSanSang() const;
    bool guiText(uint32_t idClient, const String &noiDung);
    bool guiTextNeuRanh(uint32_t idClient, const String &noiDung);

private:
    enum class LoaiSuKienWeb {
        KetNoi,
        NhanDuLieu,
        NgatKetNoi
    };

    struct SuKienWeb {
        LoaiSuKienWeb loai;
        uint32_t idClient;
        uint16_t doDai;
        char ip[16];
        char duLieu[DO_DAI_JSON_TOI_DA + 1];
    };

    static void nhanSuKienWebSocket(
        AsyncWebSocket *mayChu,
        AsyncWebSocketClient *ketNoi,
        AwsEventType loaiSuKien,
        void *doiSo,
        uint8_t *duLieu,
        size_t doDai);

    void xuLySuKienWebSocket(
        AsyncWebSocket *mayChu,
        AsyncWebSocketClient *ketNoi,
        AwsEventType loaiSuKien,
        void *doiSo,
        uint8_t *duLieu,
        size_t doDai);
    void xuLyHangSuKien();
    void guiTepTinh(AsyncWebServerRequest *yeuCau, const char *duongDan, const char *loaiNoiDung);
    void phucVuTrangThai(AsyncWebServerRequest *yeuCau);
    void phucVuKhongTimThay(AsyncWebServerRequest *yeuCau);

    static MayChuWeb *mayChuWebHienTai;

    AsyncWebServer mayChuHttp;
    AsyncWebSocket websocket;
    QueueHandle_t hangSuKienWeb;
    XuLyGiaoThuc *boXuLy;
    QuanLyLogSd *boQuanLyLogSd;
    bool daKhoiTao;
    bool daMountLittleFs;
    uint32_t thoiDiemGhiLoiWeb;
};

#endif
