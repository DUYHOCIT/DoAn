#include "QuanLyLogSd.h"

#include <SD.h>
#include <SPI.h>
#include <ArduinoJson.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#include "CauHinhPhanCung.h"

namespace {

const char *const HEADER_SU_KIEN =
    "stt,thoi_gian,uptime_ms,muc,nhom,su_kien,ip,vai_tro,chi_tiet,ram_trong";
const char *const HEADER_DIEU_KHIEN =
    "stt,thoi_gian,uptime_ms,muc,su_kien,ip,cap_so,ga,lai,xoay,goc_servo,chi_tiet";

bool ghiBomVaHeader(File &tep, const char *header) {
    const uint8_t bom[] = {0xEF, 0xBB, 0xBF};
    const size_t doDaiHeader = strlen(header);
    if (tep.write(bom, sizeof(bom)) != sizeof(bom)) return false;
    if (tep.write(reinterpret_cast<const uint8_t *>(header), doDaiHeader) != doDaiHeader) return false;
    if (tep.write(static_cast<uint8_t>('\n')) != 1) return false;
    tep.flush();
    return true;
}

constexpr uint8_t MAX_CACHE_PHIEN = 10;
constexpr uint8_t MAX_TEP_MOI_PHIEN = 16;
constexpr uint8_t SO_DONG_RAM_TAIL = 30;
constexpr uint32_t NGUONG_GHI_DE_DON_DEP_BYTE = 524288UL;
constexpr uint32_t TIMEOUT_DONG_TEP_TAI_MS = 3000UL;

struct CacheTep {
    char ten[24];
    uint32_t kichThuocByte;
};

struct CachePhien {
    uint32_t soPhien;
    char nhan[32];
    uint16_t soTepTong;
    uint64_t tongByte;
    uint8_t soTepLuu;
    CacheTep tep[MAX_TEP_MOI_PHIEN];
};

struct DongRamTail {
    char dong[256];
    uint32_t offsetByte;
};

struct RingLogNhom {
    uint32_t soPhien;
    uint32_t chiSoTep;
    uint8_t dau;
    uint8_t soLuong;
    bool dayDuTuDauTep;
    DongRamTail muc[SO_DONG_RAM_TAIL];
};

SemaphoreHandle_t mutexCache = nullptr;
CachePhien cachePhien[MAX_CACHE_PHIEN] = {};
uint8_t soCachePhien = 0;
RingLogNhom ringTail[2] = {};

bool tepDaCoHeader[2] = {false, false};
uint32_t daGhiByteTuLanDonCuoi = 0;
uint32_t thoiDiemKiemTraTepTai = 0;
char boDemGhiLo[4096];

File tepTaiCache;
char duongDanTaiCache[96] = {};
uint32_t viTriTaiCache = 0;
uint32_t thoiDiemDungTaiCache = 0;

void dongTepTaiCache() {
    if (tepTaiCache) tepTaiCache.close();
    duongDanTaiCache[0] = '\0';
    viTriTaiCache = 0;
    thoiDiemDungTaiCache = 0;
}

uint32_t laySoPhienTuChuoi(const char *tenPhien) {
    unsigned int so = 0;
    return (tenPhien != nullptr && sscanf(tenPhien, "phien_%u", &so) == 1)
        ? static_cast<uint32_t>(so) : 0;
}

bool khopTenTepNhom(const char *ten, const char *tenNhom, unsigned int &chiSo) {
    if (ten == nullptr || tenNhom == nullptr) return false;
    char mau[32];
    char kyTuDu = '\0';
    snprintf(mau, sizeof(mau), "%s_%%u.csv%%c", tenNhom);
    return sscanf(ten, mau, &chiSo, &kyTuDu) == 1 && chiSo > 0;
}

uint32_t layChiSoTepCsv(const char *ten) {
    unsigned int chiSo = 0;
    if (khopTenTepNhom(ten, "su_kien", chiSo)) return chiSo;
    if (khopTenTepNhom(ten, "dieu_khien", chiSo)) return chiSo;
    return 0;
}

void xoaTatCaRingTail() {
    if (mutexCache == nullptr) return;
    if (xSemaphoreTake(mutexCache, pdMS_TO_TICKS(50)) == pdTRUE) {
        memset(ringTail, 0, sizeof(ringTail));
        xSemaphoreGive(mutexCache);
    }
}

void dayDongVaoRingTail(uint8_t indexNhom, uint32_t soPhien, uint32_t chiSoTep,
                        bool laTepMoiTuDau, const char *dong, size_t doDai,
                        uint32_t offsetByte) {
    if (indexNhom >= 2 || soPhien == 0 || chiSoTep == 0 ||
        dong == nullptr || doDai == 0 || mutexCache == nullptr) return;
    if (xSemaphoreTake(mutexCache, pdMS_TO_TICKS(50)) != pdTRUE) return;
    RingLogNhom &r = ringTail[indexNhom];
    if (r.soPhien != soPhien || r.chiSoTep != chiSoTep) {
        memset(&r, 0, sizeof(r));
        r.soPhien = soPhien;
        r.chiSoTep = chiSoTep;
        r.dayDuTuDauTep = laTepMoiTuDau;
    }
    size_t len = doDai;
    while (len > 0 && (dong[len - 1] == '\n' || dong[len - 1] == '\r')) --len;
    if (len >= sizeof(DongRamTail::dong)) len = sizeof(DongRamTail::dong) - 1;
    memcpy(r.muc[r.dau].dong, dong, len);
    r.muc[r.dau].dong[len] = '\0';
    r.muc[r.dau].offsetByte = offsetByte;
    r.dau = static_cast<uint8_t>((r.dau + 1) % SO_DONG_RAM_TAIL);
    if (r.soLuong < SO_DONG_RAM_TAIL) ++r.soLuong;
    else r.dayDuTuDauTep = false;
    xSemaphoreGive(mutexCache);
}

void sapXepTepTrongCache(CachePhien &muc) {
    for (uint8_t i = 0; i < muc.soTepLuu; ++i) {
        for (uint8_t j = i + 1; j < muc.soTepLuu; ++j) {
            if (layChiSoTepCsv(muc.tep[j].ten) > layChiSoTepCsv(muc.tep[i].ten)) {
                const CacheTep tam = muc.tep[i];
                muc.tep[i] = muc.tep[j];
                muc.tep[j] = tam;
            }
        }
    }
}

void sapXepCachePhien(CachePhien *mang, uint8_t soLuong) {
    for (uint8_t i = 0; i < soLuong; ++i) {
        for (uint8_t j = i + 1; j < soLuong; ++j) {
            if (mang[j].soPhien > mang[i].soPhien) {
                const CachePhien tam = mang[i];
                mang[i] = mang[j];
                mang[j] = tam;
            }
        }
    }
}

void themPhienVaoCache(uint32_t soPhien, const char *nhan) {
    if (soPhien == 0 || mutexCache == nullptr) return;
    if (xSemaphoreTake(mutexCache, pdMS_TO_TICKS(50)) != pdTRUE) return;
    for (uint8_t i = 0; i < soCachePhien; ++i) {
        if (cachePhien[i].soPhien == soPhien) {
            if (nhan != nullptr && nhan[0] != '\0') strlcpy(cachePhien[i].nhan, nhan, sizeof(cachePhien[i].nhan));
            xSemaphoreGive(mutexCache);
            return;
        }
    }
    if (soCachePhien < MAX_CACHE_PHIEN) ++soCachePhien;
    memset(&cachePhien[soCachePhien - 1], 0, sizeof(CachePhien));
    cachePhien[soCachePhien - 1].soPhien = soPhien;
    if (nhan != nullptr) strlcpy(cachePhien[soCachePhien - 1].nhan, nhan, sizeof(cachePhien[soCachePhien - 1].nhan));
    sapXepCachePhien(cachePhien, soCachePhien);
    xSemaphoreGive(mutexCache);
}

void xoaPhienKhoiCache(uint32_t soPhien) {
    if (soPhien == 0 || mutexCache == nullptr) return;
    if (xSemaphoreTake(mutexCache, pdMS_TO_TICKS(50)) != pdTRUE) return;
    for (uint8_t i = 0; i < soCachePhien; ++i) {
        if (cachePhien[i].soPhien == soPhien) {
            for (uint8_t j = i; j + 1 < soCachePhien; ++j) cachePhien[j] = cachePhien[j + 1];
            --soCachePhien;
            break;
        }
    }
    xSemaphoreGive(mutexCache);
}

void capNhatTepTrongCache(const char *tenPhien, const char *tenTep, uint32_t kichThuocMoi) {
    const uint32_t soPhien = laySoPhienTuChuoi(tenPhien);
    if (soPhien == 0 || tenTep == nullptr || mutexCache == nullptr) return;
    if (xSemaphoreTake(mutexCache, pdMS_TO_TICKS(50)) != pdTRUE) return;
    for (uint8_t i = 0; i < soCachePhien; ++i) {
        if (cachePhien[i].soPhien != soPhien) continue;
        CachePhien &cp = cachePhien[i];
        for (uint8_t k = 0; k < cp.soTepLuu; ++k) {
            if (strcmp(cp.tep[k].ten, tenTep) == 0) {
                cp.tongByte = cp.tongByte >= cp.tep[k].kichThuocByte
                    ? cp.tongByte - cp.tep[k].kichThuocByte + kichThuocMoi
                    : kichThuocMoi;
                cp.tep[k].kichThuocByte = kichThuocMoi;
                xSemaphoreGive(mutexCache);
                return;
            }
        }
        ++cp.soTepTong;
        cp.tongByte += kichThuocMoi;
        if (cp.soTepLuu < MAX_TEP_MOI_PHIEN) {
            strlcpy(cp.tep[cp.soTepLuu].ten, tenTep, sizeof(cp.tep[cp.soTepLuu].ten));
            cp.tep[cp.soTepLuu].kichThuocByte = kichThuocMoi;
            ++cp.soTepLuu;
        }
        sapXepTepTrongCache(cp);
        break;
    }
    xSemaphoreGive(mutexCache);
}

bool timTepMoiNhatTrongCache(const char *tenPhien, const char *tenNhom,
                             String &ketQua, bool &canQuetSd) {
    ketQua = "";
    canQuetSd = true;
    const uint32_t soPhien = laySoPhienTuChuoi(tenPhien);
    if (soPhien == 0 || mutexCache == nullptr) return false;
    if (xSemaphoreTake(mutexCache, pdMS_TO_TICKS(50)) != pdTRUE) return false;
    bool timThay = false;
    unsigned int chiSoLonNhat = 0;
    for (uint8_t i = 0; i < soCachePhien; ++i) {
        if (cachePhien[i].soPhien != soPhien) continue;
        timThay = true;
        const CachePhien &cp = cachePhien[i];
        for (uint8_t k = 0; k < cp.soTepLuu; ++k) {
            unsigned int idx = 0;
            if (khopTenTepNhom(cp.tep[k].ten, tenNhom, idx) && idx > chiSoLonNhat) {
                chiSoLonNhat = idx;
                ketQua = cp.tep[k].ten;
            }
        }
        break;
    }
    xSemaphoreGive(mutexCache);
    if (ketQua.length() > 0) {
        canQuetSd = false;
        return true;
    }
    return timThay;
}

String taoJsonDanhSachPhienTuCache(const char *phienHienTaiLocal) {
    static CachePhien banSao[MAX_CACHE_PHIEN];
    uint8_t soLuong = 0;
    if (mutexCache != nullptr && xSemaphoreTake(mutexCache, pdMS_TO_TICKS(100)) == pdTRUE) {
        soLuong = soCachePhien;
        memcpy(banSao, cachePhien, sizeof(CachePhien) * soLuong);
        xSemaphoreGive(mutexCache);
    }
    JsonDocument taiLieu;
    JsonArray danhSach = taiLieu["danhSach"].to<JsonArray>();
    for (uint8_t i = 0; i < soLuong; ++i) {
        const CachePhien &cp = banSao[i];
        if (cp.soPhien == 0) continue;
        char tenPhien[20];
        snprintf(tenPhien, sizeof(tenPhien), "phien_%04lu", static_cast<unsigned long>(cp.soPhien));
        JsonObject muc = danhSach.add<JsonObject>();
        muc["phien"] = tenPhien;
        muc["nhan"] = cp.nhan;
        muc["laHienTai"] = (strcmp(tenPhien, phienHienTaiLocal) == 0);
        muc["soTep"] = cp.soTepTong;
        muc["tongByte"] = cp.tongByte;
        JsonArray tep = muc["tep"].to<JsonArray>();
        for (uint8_t k = 0; k < cp.soTepLuu; ++k) {
            JsonObject item = tep.add<JsonObject>();
            item["ten"] = cp.tep[k].ten;
            item["kichThuocByte"] = cp.tep[k].kichThuocByte;
        }
    }
    String noiDung;
    noiDung.reserve(1024);
    serializeJson(taiLieu, noiDung);
    return noiDung;
}

void napLaiCachePhienTuSd() {
    uint32_t cacSo[MAX_CACHE_PHIEN] = {};
    uint8_t dem = 0;
    File thuMuc = SD.open(THU_MUC_LOG_SD);
    if (thuMuc && thuMuc.isDirectory()) {
        File muc = thuMuc.openNextFile();
        while (muc) {
            if (muc.isDirectory()) {
                const char *ten = strrchr(muc.name(), '/');
                ten = ten == nullptr ? ten : ten + 1;
                unsigned int so = 0;
                if (ten != nullptr && sscanf(ten, "phien_%u", &so) == 1 && so > 0) {
                    if (dem < MAX_CACHE_PHIEN) {
                        cacSo[dem++] = so;
                    } else {
                        uint8_t nhoNhat = 0;
                        for (uint8_t i = 1; i < dem; ++i) {
                            if (cacSo[i] < cacSo[nhoNhat]) nhoNhat = i;
                        }
                        if (so > cacSo[nhoNhat]) cacSo[nhoNhat] = so;
                    }
                }
            }
            muc.close();
            muc = thuMuc.openNextFile();
        }
        thuMuc.close();
    } else if (thuMuc) {
        thuMuc.close();
    }

    for (uint8_t i = 0; i < dem; ++i) {
        for (uint8_t j = i + 1; j < dem; ++j) {
            if (cacSo[j] > cacSo[i]) {
                const uint32_t tam = cacSo[i];
                cacSo[i] = cacSo[j];
                cacSo[j] = tam;
            }
        }
    }

    static CachePhien tamCache[MAX_CACHE_PHIEN];
    uint8_t soTam = 0;
    for (uint8_t i = 0; i < dem && soTam < MAX_CACHE_PHIEN; ++i) {
        CachePhien &cp = tamCache[soTam];
        memset(&cp, 0, sizeof(cp));
        cp.soPhien = cacSo[i];
        char duongDan[96];
        snprintf(duongDan, sizeof(duongDan), "%s/phien_%04lu",
                 THU_MUC_LOG_SD, static_cast<unsigned long>(cp.soPhien));
        File tmPhien = SD.open(duongDan);
        if (!tmPhien || !tmPhien.isDirectory()) {
            if (tmPhien) tmPhien.close();
            continue;
        }
        File tep = tmPhien.openNextFile();
        while (tep) {
            if (!tep.isDirectory()) {
                const char *ten = strrchr(tep.name(), '/');
                ten = ten == nullptr ? tep.name() : ten + 1;
                if (strcmp(ten, "nhan.txt") == 0) {
                    const size_t n = tep.readBytesUntil('\n', cp.nhan, sizeof(cp.nhan) - 1);
                    cp.nhan[n] = '\0';
                    cp.nhan[strcspn(cp.nhan, "\r\n")] = '\0';
                } else {
                    const uint32_t chiSo = layChiSoTepCsv(ten);
                    if (chiSo > 0) {
                        const uint32_t kt = tep.size();
                        ++cp.soTepTong;
                        cp.tongByte += kt;
                        if (cp.soTepLuu < MAX_TEP_MOI_PHIEN) {
                            strlcpy(cp.tep[cp.soTepLuu].ten, ten, sizeof(cp.tep[cp.soTepLuu].ten));
                            cp.tep[cp.soTepLuu].kichThuocByte = kt;
                            ++cp.soTepLuu;
                        }
                    }
                }
            }
            tep.close();
            tep = tmPhien.openNextFile();
        }
        tmPhien.close();
        ++soTam;
        vTaskDelay(1);
    }
    if (mutexCache != nullptr && xSemaphoreTake(mutexCache, pdMS_TO_TICKS(100)) == pdTRUE) {
        memcpy(cachePhien, tamCache, sizeof(CachePhien) * soTam);
        soCachePhien = soTam;
        xSemaphoreGive(mutexCache);
    }
}

}

QuanLyLogSd::QuanLyLogSd()
    : hangDoi(nullptr),
      mutexSd(nullptr),
      sdSanSang(false),
      tongBanGhiDaGhi(0),
      tongBanGhiBiBoQua(0),
      trangThaiSd("KHONG_CO_THE"),
      phienHienTai(""),
      loaiThe("KHONG_RO"),
      epochDongBo(0),
      uptimeDongBo(0),
      muiGioPhut(0),
      thoiDiemMountLai(0),
      dungLuongConTrongMb(0),
      dungLuongTongMb(0),
      soLoiGhiLienTiep(0),
      coBanGhiBiBoQua(false),
      sdDay(false),
      thoiDiemDonDepCuoi(0) {
    memset(chiSoTep, 0, sizeof(chiSoTep));
    memset(kichThuocTepHienTai, 0, sizeof(kichThuocTepHienTai));
    spinTrangThaiSd = portMUX_INITIALIZER_UNLOCKED;
}

bool QuanLyLogSd::khoiTao() {
    if (hangDoi != nullptr) {
        return false;
    }
    hangDoi = xQueueCreate(SO_MUC_HANG_DOI_LOG, sizeof(BanGhiLogSd));
    mutexSd = xSemaphoreCreateMutex();
    mutexCache = xSemaphoreCreateMutex();
    if (hangDoi == nullptr || mutexSd == nullptr || mutexCache == nullptr) {
        portENTER_CRITICAL(&spinTrangThaiSd);
        strlcpy(trangThaiSd, "LOI_MOUNT", sizeof(trangThaiSd));
        portEXIT_CRITICAL(&spinTrangThaiSd);
        return false;
    }

    pinMode(CHAN_SD_CS, OUTPUT);
    digitalWrite(CHAN_SD_CS, HIGH);
    SPI.begin(CHAN_SD_CLK, CHAN_SD_MISO, CHAN_SD_MOSI, CHAN_SD_CS);
    thuMount();
    const BaseType_t taoTask = xTaskCreatePinnedToCore(
        tacVu, "tacVuGhiLogSd", 12288, this, 1, nullptr, 1);
    if (taoTask != pdPASS) {
        portENTER_CRITICAL(&spinTrangThaiSd);
        strlcpy(trangThaiSd, "LOI_MOUNT", sizeof(trangThaiSd));
        portEXIT_CRITICAL(&spinTrangThaiSd);
        return false;
    }
    return sdSanSang;
}

bool QuanLyLogSd::thuMount() {
    if (xSemaphoreTake(mutexSd, pdMS_TO_TICKS(500)) != pdTRUE) {
        portENTER_CRITICAL(&spinTrangThaiSd);
        strlcpy(trangThaiSd, "LOI_MOUNT", sizeof(trangThaiSd));
        portEXIT_CRITICAL(&spinTrangThaiSd);
        return false;
    }
    bool daMount = SD.begin(CHAN_SD_CS, SPI, TAN_SO_SPI_SD_HZ);
    uint32_t tanSoThanhCong = daMount ? TAN_SO_SPI_SD_HZ : 0;
    if (!daMount) {
        SD.end();
        daMount = SD.begin(CHAN_SD_CS, SPI, 4000000);
        tanSoThanhCong = daMount ? 4000000 : 0;
    }
    if (!daMount) {
        SD.end();
        daMount = SD.begin(CHAN_SD_CS, SPI, 1000000);
        tanSoThanhCong = daMount ? 1000000 : 0;
    }
    if (!daMount) {
        portENTER_CRITICAL(&spinTrangThaiSd);
        sdSanSang = false;
        sdDay = false;
        strlcpy(trangThaiSd, "LOI_MOUNT", sizeof(trangThaiSd));
        portEXIT_CRITICAL(&spinTrangThaiSd);
        Serial.println("SD: không mount được ở 10 MHz, 4 MHz hoặc 1 MHz; kiểm tra thẻ, dây SPI và định dạng FAT32.");
        xSemaphoreGive(mutexSd);
        return false;
    }

    strlcpy(loaiThe, SD.cardType() == CARD_SDHC ? "SDHC" :
                    SD.cardType() == CARD_SD ? "SDSC" :
                    SD.cardType() == CARD_MMC ? "MMC" : "KHONG_RO",
            sizeof(loaiThe));
    if (!SD.exists(THU_MUC_LOG_SD)) {
        SD.mkdir(THU_MUC_LOG_SD);
    }
    const bool daTaoPhien = taoPhienMoi();
    const bool duDungLuong = daTaoPhien && donDepNeuCan();
    bool selfTestDat = false;
    if (daTaoPhien && duDungLuong) {
        char duongDan[96];
        char dong[256];
        snprintf(duongDan, sizeof(duongDan), "%s/%s/su_kien_01.csv",
                 THU_MUC_LOG_SD, phienHienTai);
        const char *reset = esp_reset_reason() == ESP_RST_POWERON ? "POWERON" :
                            esp_reset_reason() == ESP_RST_BROWNOUT ? "BROWNOUT" :
                            esp_reset_reason() == ESP_RST_SW ? "SW_RESET" :
                            esp_reset_reason() == ESP_RST_TASK_WDT ? "TASK_WDT" : "RESET_KHAC";
        const int soByte = snprintf(dong, sizeof(dong),
            "1,-,%lu,THONG_TIN,HE_THONG,KHOI_DONG,-,-,%s,%lu\n",
            static_cast<unsigned long>(millis()), reset,
            static_cast<unsigned long>(ESP.getFreeHeap()));
        selfTestDat = soByte > 0 && static_cast<size_t>(soByte) < sizeof(dong) &&
                      ghiDong(duongDan, layHeader(NhomLogSd::SuKien), dong);
        uint32_t kichThuocSelfTest = 0;
        if (selfTestDat) {
            File kiemTra = SD.open(duongDan, FILE_READ);
            selfTestDat = kiemTra && kiemTra.size() > 0;
            if (kiemTra) kichThuocSelfTest = kiemTra.size();
            if (kiemTra) {
                kiemTra.close();
            }
        }
        if (selfTestDat) {
            chiSoTep[static_cast<uint8_t>(NhomLogSd::SuKien)] = 1;
            kichThuocTepHienTai[static_cast<uint8_t>(NhomLogSd::SuKien)] =
                kichThuocSelfTest;
            portENTER_CRITICAL(&spinTrangThaiSd);
            ++tongBanGhiDaGhi;
            portEXIT_CRITICAL(&spinTrangThaiSd);
        }
    }
    portENTER_CRITICAL(&spinTrangThaiSd);
    sdSanSang = daTaoPhien && (!duDungLuong || selfTestDat);
    sdDay = daTaoPhien && !duDungLuong;
    strlcpy(trangThaiSd, !daTaoPhien ? "LOI_MOUNT" :
            !duDungLuong ? "DAY" :
            selfTestDat ? "SAN_SANG" : "LOI_MOUNT", sizeof(trangThaiSd));
    portEXIT_CRITICAL(&spinTrangThaiSd);
    capNhatDungLuong();
    if (sdSanSang && selfTestDat) {
        Serial.printf("SD: nhận %s, tổng %lu MB, trống %lu MB; tự kiểm tra ghi/đọc đạt: %s/%s/su_kien_01.csv\n",
                      loaiThe,
                      static_cast<unsigned long>(dungLuongTongMb),
                      static_cast<unsigned long>(dungLuongConTrongMb),
                      THU_MUC_LOG_SD,
                      phienHienTai);
    } else if (daTaoPhien && !duDungLuong) {
        Serial.printf("SD: nhận %s nhưng đã chạm ngưỡng dung lượng; tạm ngưng ghi log. Phiên: %s\n",
                      loaiThe, phienHienTai);
    } else {
        Serial.println("SD: mount được nhưng tự kiểm tra tạo phiên/ghi/đọc lại thất bại.");
    }
    xSemaphoreGive(mutexSd);
    return sdSanSang;
}

bool QuanLyLogSd::taoPhienMoi() {
    File thuMuc = SD.open(THU_MUC_LOG_SD);
    if (!thuMuc || !thuMuc.isDirectory()) {
        return false;
    }
    uint32_t soLonNhat = 0;
    File tep = thuMuc.openNextFile();
    while (tep) {
        if (tep.isDirectory()) {
            const char *ten = strrchr(tep.name(), '/');
            ten = ten == nullptr ? tep.name() : ten + 1;
            unsigned int so = 0;
            if (sscanf(ten, "phien_%u", &so) == 1 && so > soLonNhat) {
                soLonNhat = so;
            }
        }
        tep.close();
        tep = thuMuc.openNextFile();
    }
    thuMuc.close();

    snprintf(phienHienTai, sizeof(phienHienTai), "phien_%04lu",
             static_cast<unsigned long>(soLonNhat + 1));
    char duongDan[96];
    snprintf(duongDan, sizeof(duongDan), "%s/%s", THU_MUC_LOG_SD, phienHienTai);
    if (!SD.mkdir(duongDan)) {
        return false;
    }
    memset(chiSoTep, 0, sizeof(chiSoTep));
    memset(kichThuocTepHienTai, 0, sizeof(kichThuocTepHienTai));
    return true;
}

void QuanLyLogSd::ghiSuKien(
    const char *nhomSuKien,
    const char *muc,
    const char *suKien,
    uint32_t idClient,
    const char *ip,
    const char *vaiTro,
    const char *chiTiet) {
    if (hangDoi == nullptr) {
        portENTER_CRITICAL(&spinTrangThaiSd);
        ++tongBanGhiBiBoQua;
        portEXIT_CRITICAL(&spinTrangThaiSd);
        return;
    }
    BanGhiLogSd banGhi = {};
    banGhi.nhom = NhomLogSd::SuKien;
    banGhi.uptimeMs = millis();
    banGhi.idClient = idClient;
    strlcpy(banGhi.nhomSuKien, nhomSuKien == nullptr ? "" : nhomSuKien,
            sizeof(banGhi.nhomSuKien));
    strlcpy(banGhi.muc, muc == nullptr ? "" : muc, sizeof(banGhi.muc));
    strlcpy(banGhi.suKien, suKien == nullptr ? "" : suKien, sizeof(banGhi.suKien));
    strlcpy(banGhi.ip, ip == nullptr ? "" : ip, sizeof(banGhi.ip));
    strlcpy(banGhi.vaiTro, vaiTro == nullptr ? "" : vaiTro, sizeof(banGhi.vaiTro));
    strlcpy(banGhi.chiTiet, chiTiet == nullptr ? "" : chiTiet, sizeof(banGhi.chiTiet));
    lamSach(banGhi.nhomSuKien);
    lamSach(banGhi.muc);
    lamSach(banGhi.suKien);
    lamSach(banGhi.ip);
    lamSach(banGhi.vaiTro);
    lamSach(banGhi.chiTiet);
    if (xQueueSendToBack(hangDoi, &banGhi, 0) != pdTRUE) {
        portENTER_CRITICAL(&spinTrangThaiSd);
        ++tongBanGhiBiBoQua;
        portEXIT_CRITICAL(&spinTrangThaiSd);
        coBanGhiBiBoQua = true;
    }
}

void QuanLyLogSd::ghiSuCo(
    const char *muc, const char *suKien, const char *trangThai,
    uint32_t idClient, const char *ip,
    const char *vaiTro, const char *chiTiet, int16_t ga, int16_t lai,
    int16_t xoay, float tocDoTrai, float tocDoPhai, uint8_t pwmTrai,
    uint8_t pwmPhai, float gocServo, int16_t vanTocGap, uint8_t capSo,
    bool dungKhanCap, uint32_t msNhipTim, const char *cheDoMang) {
    BanGhiLogSd banGhi = {};
    banGhi.nhom = NhomLogSd::SuKien;
    banGhi.uptimeMs = millis();
    banGhi.idClient = idClient;
    strlcpy(banGhi.nhomSuKien, "SU_CO", sizeof(banGhi.nhomSuKien));
    strlcpy(banGhi.muc, muc == nullptr ? "" : muc, sizeof(banGhi.muc));
    strlcpy(banGhi.suKien, suKien == nullptr ? "" : suKien, sizeof(banGhi.suKien));
    strlcpy(banGhi.ip, ip == nullptr ? "" : ip, sizeof(banGhi.ip));
    strlcpy(banGhi.vaiTro, vaiTro == nullptr ? "" : vaiTro, sizeof(banGhi.vaiTro));
    snprintf(banGhi.chiTiet, sizeof(banGhi.chiTiet),
             "%s;trang_thai=%s;ga=%d;lai=%d;pwm=%u/%u;goc=%.1f;so=%u",
             chiTiet == nullptr ? "" : chiTiet,
             trangThai == nullptr ? "" : trangThai,
             ga, lai, pwmTrai, pwmPhai, gocServo, capSo);
    banGhi.ga = ga;
    banGhi.lai = lai;
    banGhi.xoay = xoay;
    banGhi.gocServo = gocServo;
    banGhi.capSo = capSo;
    lamSach(banGhi.nhomSuKien);
    lamSach(banGhi.muc);
    lamSach(banGhi.suKien);
    lamSach(banGhi.ip);
    lamSach(banGhi.vaiTro);
    lamSach(banGhi.chiTiet);
    if (hangDoi == nullptr || xQueueSendToBack(hangDoi, &banGhi, 0) != pdTRUE) {
        portENTER_CRITICAL(&spinTrangThaiSd);
        ++tongBanGhiBiBoQua;
        portEXIT_CRITICAL(&spinTrangThaiSd);
        coBanGhiBiBoQua = true;
    }
}

void QuanLyLogSd::ghiDongCo(
    const char *muc, const char *suKien, uint32_t idClient, const char *ip,
    int16_t ga, int16_t lai, int16_t xoay, float gocServo,
    uint8_t capSo, const char *chiTiet) {
    BanGhiLogSd banGhi = {};
    banGhi.nhom = NhomLogSd::DieuKhien;
    banGhi.uptimeMs = millis();
    banGhi.idClient = idClient;
    strlcpy(banGhi.ip, ip == nullptr ? "" : ip, sizeof(banGhi.ip));
    banGhi.ga = ga;
    banGhi.lai = lai;
    banGhi.xoay = xoay;
    banGhi.gocServo = gocServo;
    banGhi.capSo = capSo;
    strlcpy(banGhi.muc, muc == nullptr ? "" : muc, sizeof(banGhi.muc));
    strlcpy(banGhi.suKien, suKien == nullptr ? "" : suKien, sizeof(banGhi.suKien));
    strlcpy(banGhi.chiTiet, chiTiet == nullptr ? "" : chiTiet, sizeof(banGhi.chiTiet));
    lamSach(banGhi.muc);
    lamSach(banGhi.suKien);
    lamSach(banGhi.ip);
    lamSach(banGhi.chiTiet);
    if (hangDoi == nullptr || xQueueSendToBack(hangDoi, &banGhi, 0) != pdTRUE) {
        portENTER_CRITICAL(&spinTrangThaiSd);
        ++tongBanGhiBiBoQua;
        portEXIT_CRITICAL(&spinTrangThaiSd);
        coBanGhiBiBoQua = true;
    }
}

void QuanLyLogSd::ghiTayGap(
    const char *muc, const char *suKien, uint32_t idClient,
    const char *ip, float gocServo, const char *chiTiet) {
    BanGhiLogSd banGhi = {};
    banGhi.nhom = NhomLogSd::DieuKhien;
    banGhi.uptimeMs = millis();
    banGhi.idClient = idClient;
    strlcpy(banGhi.ip, ip == nullptr ? "" : ip, sizeof(banGhi.ip));
    banGhi.gocServo = gocServo;
    strlcpy(banGhi.muc, muc == nullptr ? "" : muc, sizeof(banGhi.muc));
    strlcpy(banGhi.suKien, suKien == nullptr ? "" : suKien, sizeof(banGhi.suKien));
    strlcpy(banGhi.chiTiet, chiTiet == nullptr ? "" : chiTiet, sizeof(banGhi.chiTiet));
    lamSach(banGhi.muc);
    lamSach(banGhi.suKien);
    lamSach(banGhi.ip);
    lamSach(banGhi.chiTiet);
    if (hangDoi == nullptr || xQueueSendToBack(hangDoi, &banGhi, 0) != pdTRUE) {
        portENTER_CRITICAL(&spinTrangThaiSd);
        ++tongBanGhiBiBoQua;
        portEXIT_CRITICAL(&spinTrangThaiSd);
        coBanGhiBiBoQua = true;
    }
}

void QuanLyLogSd::datDongBoThoiGian(uint32_t epochSec, int16_t muiGioPhutMoi) {
    if (epochSec < 1700000000UL) return;
    portENTER_CRITICAL(&spinTrangThaiSd);
    epochDongBo = epochSec;
    uptimeDongBo = millis();
    muiGioPhut = constrain(muiGioPhutMoi, -720, 840);
    portEXIT_CRITICAL(&spinTrangThaiSd);
}

void QuanLyLogSd::layTrangThai(
    bool &sanSang, char *trangThai, size_t kichThuoc,
    uint32_t &conTrongMb) const {
    portENTER_CRITICAL(&spinTrangThaiSd);
    sanSang = sdSanSang;
    strlcpy(trangThai, trangThaiSd, kichThuoc);
    conTrongMb = dungLuongConTrongMb;
    portEXIT_CRITICAL(&spinTrangThaiSd);
}

uint32_t QuanLyLogSd::soBanGhiDaGhi() const {
    portENTER_CRITICAL(&spinTrangThaiSd);
    const uint32_t ketQua = tongBanGhiDaGhi;
    portEXIT_CRITICAL(&spinTrangThaiSd);
    return ketQua;
}
uint32_t QuanLyLogSd::soBanGhiBiBoQua() const {
    portENTER_CRITICAL(&spinTrangThaiSd);
    const uint32_t ketQua = tongBanGhiBiBoQua;
    portEXIT_CRITICAL(&spinTrangThaiSd);
    return ketQua;
}
const char *QuanLyLogSd::layPhienHienTai() const { return phienHienTai; }
const char *QuanLyLogSd::layLoaiThe() const { return loaiThe; }
uint32_t QuanLyLogSd::layDungLuongTongMb() const { return dungLuongTongMb; }

void QuanLyLogSd::tacVu(void *doiSo) {
    static_cast<QuanLyLogSd *>(doiSo)->chayTacVu();
}

void QuanLyLogSd::chayTacVu() {
    BanGhiLogSd cacBanGhi[16];
    for (;;) {
        bool sdDangSanSang;
        portENTER_CRITICAL(&spinTrangThaiSd);
        sdDangSanSang = sdSanSang;
        portEXIT_CRITICAL(&spinTrangThaiSd);
        if (!sdDangSanSang) {
            if (static_cast<uint32_t>(millis() - thoiDiemMountLai) >= CHU_KY_THU_KET_NOI_LAI_SD_MS) {
                thoiDiemMountLai = millis();
                if (thuMount()) {
                    ghiSuKien("HE_THONG", "CANH_BAO", "SD_KET_NOI_LAI");
                }
            }
            vTaskDelay(pdMS_TO_TICKS(250));
            continue;
        }
        if (coBanGhiBiBoQua && uxQueueSpacesAvailable(hangDoi) > 0) {
            coBanGhiBiBoQua = false;
            ghiSuKien("SU_CO", "CANH_BAO", "LOG_BI_BO_QUA", 0, "", "",
                      "hang_doi_log_tung_day");
        }
        if (static_cast<uint32_t>(millis() - thoiDiemDonDepCuoi) >= 300000) {
            thoiDiemDonDepCuoi = millis();
            if (xSemaphoreTake(mutexSd, pdMS_TO_TICKS(500)) == pdTRUE) {
                if (!donDepNeuCan()) {
                    portENTER_CRITICAL(&spinTrangThaiSd);
                    strlcpy(trangThaiSd, "DAY", sizeof(trangThaiSd));
                    sdDay = true;
                    portEXIT_CRITICAL(&spinTrangThaiSd);
                } else {
                    portENTER_CRITICAL(&spinTrangThaiSd);
                    sdDay = false;
                    portEXIT_CRITICAL(&spinTrangThaiSd);
                }
                xSemaphoreGive(mutexSd);
            }
        }
        bool sdDangDay;
        portENTER_CRITICAL(&spinTrangThaiSd);
        sdDangDay = sdDay;
        portEXIT_CRITICAL(&spinTrangThaiSd);
        if (sdDangDay) {
            vTaskDelay(pdMS_TO_TICKS(250));
            continue;
        }
        uint8_t soLuong = 0;
        if (xQueueReceive(hangDoi, &cacBanGhi[soLuong], pdMS_TO_TICKS(CHU_KY_GHI_LO_LOG_MS)) == pdTRUE) {
            ++soLuong;
            const uint32_t batDauCho = millis();
            bool canGhiNgay = strcmp(cacBanGhi[0].nhomSuKien, "SU_CO") == 0 ||
                strcmp(cacBanGhi[0].muc, "LOI") == 0 ||
                strcmp(cacBanGhi[0].muc, "NGHIEM_TRONG") == 0 ||
                uxQueueMessagesWaiting(hangDoi) >= 24;
            while (soLuong < 16 &&
                   static_cast<uint32_t>(millis() - batDauCho) < CHU_KY_GHI_LO_LOG_MS) {
                if (uxQueueMessagesWaiting(hangDoi) >= 24) {
                    canGhiNgay = true;
                }
                if (xQueueReceive(hangDoi, &cacBanGhi[soLuong],
                                  canGhiNgay ? 0 : pdMS_TO_TICKS(50)) != pdTRUE) {
                    if (canGhiNgay) break;
                    continue;
                }
                if (strcmp(cacBanGhi[soLuong].nhomSuKien, "SU_CO") == 0 ||
                    strcmp(cacBanGhi[soLuong].muc, "LOI") == 0 ||
                    strcmp(cacBanGhi[soLuong].muc, "NGHIEM_TRONG") == 0) {
                    canGhiNgay = true;
                }
                ++soLuong;
                if (canGhiNgay) break;
            }
            ghiLo(cacBanGhi, soLuong);
        }
    }
}

bool QuanLyLogSd::ghiLo(BanGhiLogSd *cacBanGhi, uint8_t soLuong) {
    if (xSemaphoreTake(mutexSd, pdMS_TO_TICKS(1500)) != pdTRUE) {
        portENTER_CRITICAL(&spinTrangThaiSd);
        tongBanGhiBiBoQua += soLuong;
        portEXIT_CRITICAL(&spinTrangThaiSd);
        return false;
    }
    bool thanhCong = true;
    uint8_t tongDaGhiTrongLo = 0;
    for (uint8_t indexNhom = 0; indexNhom < 2; ++indexNhom) {
        const NhomLogSd nhom = static_cast<NhomLogSd>(indexNhom);
        bool coDuLieu = false;
        for (uint8_t i = 0; i < soLuong; ++i) {
            if (cacBanGhi[i].nhom == nhom) {
                coDuLieu = true;
                break;
            }
        }
        if (!coDuLieu) continue;
        char duongDan[96];
        if (!damBaoTep(nhom, duongDan, sizeof(duongDan))) {
            thanhCong = false;
            break;
        }
        const bool tepChuaTonTai = !SD.exists(duongDan);
        File tep = SD.open(duongDan, FILE_APPEND);
        if (!tep) {
            thanhCong = false;
            break;
        }
        const uint8_t index = static_cast<uint8_t>(nhom);
        const uint32_t kichThuocBanDau =
            tepChuaTonTai ? 0U : static_cast<uint32_t>(tep.size());
        const bool tepMoi = tepChuaTonTai || kichThuocBanDau == 0;
        if (tepMoi) {
            const char *header = layHeader(nhom);
            if (!ghiBomVaHeader(tep, header)) {
                tep.close();
                SD.remove(duongDan);
                thanhCong = false;
                break;
            }
            kichThuocTepHienTai[index] =
                3U + static_cast<uint32_t>(strlen(header)) + 1U;
        } else {
            kichThuocTepHienTai[index] = kichThuocBanDau;
        }
        if (thanhCong) {
            for (uint8_t i = 0; i < soLuong; ++i) {
                if (cacBanGhi[i].nhom != nhom) continue;
                if (!ghiMotBan(tep, cacBanGhi[i], kichThuocTepHienTai[index])) {
                    thanhCong = false;
                    break;
                }
                ++tongDaGhiTrongLo;
            }
        }
        tep.close();
        if (!thanhCong) {
            break;
        }
    }
    if (tongDaGhiTrongLo < soLuong) {
        portENTER_CRITICAL(&spinTrangThaiSd);
        tongBanGhiBiBoQua += static_cast<uint32_t>(soLuong - tongDaGhiTrongLo);
        portEXIT_CRITICAL(&spinTrangThaiSd);
    }
    if (thanhCong) {
        soLoiGhiLienTiep = 0;
    } else if (++soLoiGhiLienTiep >= 3) {
        portENTER_CRITICAL(&spinTrangThaiSd);
        sdSanSang = false;
        strlcpy(trangThaiSd, "LOI_GHI", sizeof(trangThaiSd));
        portEXIT_CRITICAL(&spinTrangThaiSd);
        SD.end();
    }
    xSemaphoreGive(mutexSd);
    return thanhCong;
}

bool QuanLyLogSd::ghiMotBan(
    File &tep, BanGhiLogSd &banGhi, uint32_t &kichThuocTep) {
    char thoiGian[24];
    layThoiGian(banGhi.uptimeMs, thoiGian, sizeof(thoiGian));
    char dong[256];
    uint32_t stt;
    portENTER_CRITICAL(&spinTrangThaiSd);
    stt = tongBanGhiDaGhi + 1;
    portEXIT_CRITICAL(&spinTrangThaiSd);
    int soByte = 0;
    switch (banGhi.nhom) {
        case NhomLogSd::SuKien:
            soByte = snprintf(dong, sizeof(dong), "%lu,%s,%lu,%s,%s,%s,%s,%s,%s,%lu\n",
                static_cast<unsigned long>(stt), thoiGian,
                static_cast<unsigned long>(banGhi.uptimeMs), banGhi.muc,
                banGhi.nhomSuKien, banGhi.suKien, banGhi.ip, banGhi.vaiTro,
                banGhi.chiTiet, static_cast<unsigned long>(ESP.getFreeHeap()));
            break;
        case NhomLogSd::DieuKhien:
            soByte = snprintf(dong, sizeof(dong), "%lu,%s,%lu,%s,%s,%s,%u,%d,%d,%d,%.1f,%s\n",
                static_cast<unsigned long>(stt), thoiGian,
                static_cast<unsigned long>(banGhi.uptimeMs), banGhi.muc,
                banGhi.suKien, banGhi.ip, banGhi.capSo, banGhi.ga, banGhi.lai,
                banGhi.xoay, banGhi.gocServo, banGhi.chiTiet);
            break;
    }
    if (soByte < 0 || static_cast<size_t>(soByte) >= sizeof(dong)) {
        return false;
    }
    if (tep.print(dong) != static_cast<size_t>(soByte)) {
        return false;
    }
    kichThuocTep += static_cast<uint32_t>(soByte);
    portENTER_CRITICAL(&spinTrangThaiSd);
    ++tongBanGhiDaGhi;
    portEXIT_CRITICAL(&spinTrangThaiSd);
    return true;
}

bool QuanLyLogSd::damBaoTep(NhomLogSd nhom, char *duongDan, size_t kichThuoc) {
    const uint8_t index = static_cast<uint8_t>(nhom);
    uint32_t ungVien = chiSoTep[index] == 0 ? 1 : chiSoTep[index];
    if (kichThuocTepHienTai[index] >= KICH_THUOC_TEP_LOG_TOI_DA) {
        kichThuocTepHienTai[index] = 0;
        ++ungVien;
    }
    while (ungVien <= 9999) {
        snprintf(duongDan, kichThuoc, "%s/%s/%s_%02lu.csv",
                 THU_MUC_LOG_SD, phienHienTai, layTenNhom(nhom),
                 static_cast<unsigned long>(ungVien));
        if (!SD.exists(duongDan)) {
            chiSoTep[index] = ungVien;
            return true;
        }
        if (kichThuocTepHienTai[index] < KICH_THUOC_TEP_LOG_TOI_DA) {
            chiSoTep[index] = ungVien;
            return true;
        }
        ++ungVien;
    }
    return false;
}

bool QuanLyLogSd::ghiDong(const char *duongDan, const char *header, const char *dong) {
    const bool tepChuaTonTai = !SD.exists(duongDan);
    File tep = SD.open(duongDan, FILE_APPEND);
    if (!tep) {
        return false;
    }
    const bool tepMoi = tepChuaTonTai || tep.size() == 0;
    if (tepMoi) {
        if (!ghiBomVaHeader(tep, header)) {
            tep.close();
            SD.remove(duongDan);
            return false;
        }
    }
    const bool thanhCong = tep.print(dong) == strlen(dong);
    tep.close();
    return thanhCong;
}

void QuanLyLogSd::capNhatDungLuong() {
    const uint64_t tong = SD.totalBytes();
    const uint64_t daDung = SD.usedBytes();
    const uint32_t tongMb = static_cast<uint32_t>(SD.cardSize() / (1024ULL * 1024ULL));
    const uint32_t conTrongMb = tong > daDung
        ? static_cast<uint32_t>((tong - daDung) / (1024ULL * 1024ULL))
        : 0;
    portENTER_CRITICAL(&spinTrangThaiSd);
    dungLuongTongMb = tongMb;
    dungLuongConTrongMb = conTrongMb;
    portEXIT_CRITICAL(&spinTrangThaiSd);
}

bool QuanLyLogSd::donDepNeuCan() {
    capNhatDungLuong();
    uint32_t nguongTrongMb = DUNG_LUONG_TRONG_TOI_THIEU_MB;
    if (dungLuongTongMb < 320) {
        nguongTrongMb = dungLuongTongMb / 10U;
        if (nguongTrongMb == 0) nguongTrongMb = 1;
    }
    const uint64_t gioiHanLog = static_cast<uint64_t>(TONG_DUNG_LUONG_LOG_TOI_DA_MB) *
                                1024ULL * 1024ULL;
    while (dungLuongConTrongMb < nguongTrongMb || tinhDungLuongLog() > gioiHanLog) {
        File goc = SD.open(THU_MUC_LOG_SD);
        uint32_t soPhienCuNhat = UINT32_MAX;
        if (goc && goc.isDirectory()) {
            File muc = goc.openNextFile();
            while (muc) {
                if (muc.isDirectory()) {
                    const char *ten = strrchr(muc.name(), '/');
                    ten = ten == nullptr ? muc.name() : ten + 1;
                    unsigned int so = 0;
                    if (sscanf(ten, "phien_%u", &so) == 1 &&
                        strcmp(ten, phienHienTai) != 0 && so < soPhienCuNhat) {
                        soPhienCuNhat = so;
                    }
                }
                muc.close();
                muc = goc.openNextFile();
            }
            goc.close();
        } else if (goc) {
            goc.close();
        }
        if (soPhienCuNhat != UINT32_MAX) {
            char tenPhien[20];
            char duongDan[96];
            snprintf(tenPhien, sizeof(tenPhien), "phien_%04lu",
                     static_cast<unsigned long>(soPhienCuNhat));
            snprintf(duongDan, sizeof(duongDan), "%s/%s", THU_MUC_LOG_SD, tenPhien);
            if (!xoaPhienLog(duongDan)) return false;
            ghiSuKien("HE_THONG", "CANH_BAO", "SD_DON_DEP", 0, "", "",
                      tenPhien);
        } else {
            if (!xoaTepLogCuNhat()) return false;
            ghiSuKien("HE_THONG", "CANH_BAO", "SD_DON_DEP", 0, "", "",
                      "xoa_tep_cu_trong_phien_hien_tai");
        }
        capNhatDungLuong();
    }
    portENTER_CRITICAL(&spinTrangThaiSd);
    strlcpy(trangThaiSd, "SAN_SANG", sizeof(trangThaiSd));
    portEXIT_CRITICAL(&spinTrangThaiSd);
    return true;
}

uint64_t QuanLyLogSd::tinhDungLuongLog() {
    uint64_t tong = 0;
    File goc = SD.open(THU_MUC_LOG_SD);
    if (!goc || !goc.isDirectory()) {
        if (goc) goc.close();
        return 0;
    }
    File phien = goc.openNextFile();
    while (phien) {
        if (phien.isDirectory()) {
            File tep = phien.openNextFile();
            while (tep) {
                if (!tep.isDirectory()) tong += tep.size();
                tep.close();
                tep = phien.openNextFile();
            }
        }
        phien.close();
        phien = goc.openNextFile();
    }
    goc.close();
    return tong;
}

bool QuanLyLogSd::xoaPhienLog(const char *duongDan) {
    for (;;) {
        File thuMuc = SD.open(duongDan);
        if (!thuMuc || !thuMuc.isDirectory()) {
            if (thuMuc) thuMuc.close();
            return false;
        }
        File tep = thuMuc.openNextFile();
        if (!tep) {
            thuMuc.close();
            return SD.rmdir(duongDan);
        }
        if (tep.isDirectory()) {
            tep.close();
            thuMuc.close();
            return false;
        }
        const char *ten = strrchr(tep.name(), '/');
        ten = ten == nullptr ? tep.name() : ten + 1;
        char duongDanTep[96];
        snprintf(duongDanTep, sizeof(duongDanTep), "%s/%s", duongDan, ten);
        tep.close();
        thuMuc.close();
        if (!SD.remove(duongDanTep)) return false;
    }
}

bool QuanLyLogSd::xoaTepLogCuNhat() {
    char duongDanPhien[96];
    snprintf(duongDanPhien, sizeof(duongDanPhien), "%s/%s",
             THU_MUC_LOG_SD, phienHienTai);
    File thuMuc = SD.open(duongDanPhien);
    if (!thuMuc || !thuMuc.isDirectory()) {
        if (thuMuc) thuMuc.close();
        return false;
    }
    static const char *const cacTenNhom[] = {
        "su_kien", "dieu_khien"
    };
    unsigned int indexCuNhat = UINT32_MAX;
    char duongDanCuNhat[96] = {};
    File tep = thuMuc.openNextFile();
    while (tep) {
        if (!tep.isDirectory()) {
            const char *ten = strrchr(tep.name(), '/');
            ten = ten == nullptr ? tep.name() : ten + 1;
            for (uint8_t indexNhom = 0;
                 indexNhom < sizeof(cacTenNhom) / sizeof(cacTenNhom[0]);
                 ++indexNhom) {
                const char *nhom = cacTenNhom[indexNhom];
                char mau[36];
                unsigned int index = 0;
                char kyTuDu = '\0';
                snprintf(mau, sizeof(mau), "%s_%%u.csv%%c", nhom);
                if (sscanf(ten, mau, &index, &kyTuDu) == 1 &&
                    index < chiSoTep[indexNhom] &&
                    index < indexCuNhat) {
                    indexCuNhat = index;
                    snprintf(duongDanCuNhat, sizeof(duongDanCuNhat),
                             "%s/%s", duongDanPhien, ten);
                }
            }
        }
        tep.close();
        tep = thuMuc.openNextFile();
    }
    thuMuc.close();
    return duongDanCuNhat[0] != '\0' && SD.remove(duongDanCuNhat);
}

void QuanLyLogSd::layThoiGian(uint32_t uptimeMs, char *ketQua, size_t kichThuoc) const {
    uint32_t epochDongBoLocal;
    uint32_t uptimeDongBoLocal;
    int16_t muiGioPhutLocal;
    portENTER_CRITICAL(&spinTrangThaiSd);
    epochDongBoLocal = epochDongBo;
    uptimeDongBoLocal = uptimeDongBo;
    muiGioPhutLocal = muiGioPhut;
    portEXIT_CRITICAL(&spinTrangThaiSd);
    if (epochDongBoLocal == 0) {
        strlcpy(ketQua, "-", kichThuoc);
        return;
    }
    const int32_t chenhLechMs =
        static_cast<int32_t>(uptimeMs - uptimeDongBoLocal);
    const int64_t epoch = static_cast<int64_t>(epochDongBoLocal) +
        static_cast<int64_t>(chenhLechMs / 1000) +
        static_cast<int64_t>(muiGioPhutLocal) * 60LL;
    if (epoch <= 0) {
        strlcpy(ketQua, "-", kichThuoc);
        return;
    }
    struct tm thoiGian;
    const time_t epochTime = static_cast<time_t>(epoch);
    if (gmtime_r(&epochTime, &thoiGian) == nullptr) {
        strlcpy(ketQua, "-", kichThuoc);
        return;
    }
    strftime(ketQua, kichThuoc, "%Y-%m-%d %H:%M:%S", &thoiGian);
}

void QuanLyLogSd::lamSach(char *chuoi) {
    for (char *kyTu = chuoi; *kyTu != '\0'; ++kyTu) {
        if (*kyTu == ',' || *kyTu == '\r' || *kyTu == '\n' || *kyTu == '"') {
            *kyTu = ' ';
        }
    }
}

const char *QuanLyLogSd::layTenNhom(NhomLogSd nhom) {
    switch (nhom) {
        case NhomLogSd::SuKien: return "su_kien";
        case NhomLogSd::DieuKhien: return "dieu_khien";
    }
    return "su_kien";
}

const char *QuanLyLogSd::layHeader(NhomLogSd nhom) {
    switch (nhom) {
        case NhomLogSd::SuKien: return HEADER_SU_KIEN;
        case NhomLogSd::DieuKhien: return HEADER_DIEU_KHIEN;
    }
    return HEADER_SU_KIEN;
}

bool QuanLyLogSd::xacThucAdmin(AsyncWebServerRequest *yeuCau) const {
    if (!yeuCau->hasHeader("X-Ma-Pin")) {
        yeuCau->send(401, "application/json; charset=utf-8", "{\"loi\":\"khong_co_quyen\"}");
        return false;
    }
    const String maPin = yeuCau->getHeader("X-Ma-Pin")->value();
    if (maPin != MA_PIN_QUAN_TRI) {
        yeuCau->send(401, "application/json; charset=utf-8", "{\"loi\":\"khong_co_quyen\"}");
        return false;
    }
    return true;
}

bool QuanLyLogSd::laTenPhienHopLe(const String &ten) {
    if (!ten.startsWith("phien_") || ten.length() < 7 || ten.length() > 14 ||
        ten.indexOf("..") >= 0 || ten.indexOf('/') >= 0 || ten.indexOf('\\') >= 0) {
        return false;
    }
    for (size_t i = 6; i < ten.length(); ++i) {
        if (!isDigit(static_cast<unsigned char>(ten[i]))) {
            return false;
        }
    }
    return true;
}

bool QuanLyLogSd::tachDongCsv(char *dong, char **cot, uint8_t &soCot, uint8_t toiDaCot) {
    soCot = 0;
    if (dong == nullptr || cot == nullptr || toiDaCot == 0) {
        return false;
    }
    cot[soCot++] = dong;
    for (char *kyTu = dong; *kyTu != '\0'; ++kyTu) {
        if (*kyTu == ',') {
            *kyTu = '\0';
            if (soCot >= toiDaCot) {
                return false;
            }
            cot[soCot++] = kyTu + 1;
        }
    }
    return true;
}

void QuanLyLogSd::phucVuThongTin(AsyncWebServerRequest *yeuCau) {
    if (!xacThucAdmin(yeuCau)) {
        return;
    }
    bool sanSang;
    char trangThai[16];
    char loai[12];
    char phien[20];
    uint32_t tongMb;
    uint32_t conTrongMb;
    uint32_t daGhi;
    uint32_t biBoQua;
    portENTER_CRITICAL(&spinTrangThaiSd);
    sanSang = sdSanSang;
    strlcpy(trangThai, trangThaiSd, sizeof(trangThai));
    strlcpy(loai, loaiThe, sizeof(loai));
    strlcpy(phien, phienHienTai, sizeof(phien));
    tongMb = dungLuongTongMb;
    conTrongMb = dungLuongConTrongMb;
    daGhi = tongBanGhiDaGhi;
    biBoQua = tongBanGhiBiBoQua;
    portEXIT_CRITICAL(&spinTrangThaiSd);
    if (!sanSang) {
        yeuCau->send(503, "application/json; charset=utf-8", "{\"loi\":\"the_sd_khong_san_sang\"}");
        return;
    }
    JsonDocument taiLieu;
    taiLieu["sdSanSang"] = sanSang;
    taiLieu["trangThaiSd"] = trangThai;
    taiLieu["loaiThe"] = loai;
    taiLieu["tongMb"] = tongMb;
    taiLieu["daDungMb"] = tongMb > conTrongMb ? tongMb - conTrongMb : 0;
    taiLieu["conTrongMb"] = conTrongMb;
    taiLieu["phienHienTai"] = phien;
    taiLieu["soBanGhiDaGhi"] = daGhi;
    taiLieu["soBanGhiBiBoQua"] = biBoQua;
    String noiDung;
    serializeJson(taiLieu, noiDung);
    yeuCau->send(200, "application/json; charset=utf-8", noiDung);
}

void QuanLyLogSd::phucVuPhien(AsyncWebServerRequest *yeuCau) {
    if (!xacThucAdmin(yeuCau)) {
        return;
    }
    bool sanSang;
    char trangThai[16];
    uint32_t conTrongMb;
    layTrangThai(sanSang, trangThai, sizeof(trangThai), conTrongMb);
    if (!sanSang || xSemaphoreTake(mutexSd, pdMS_TO_TICKS(300)) != pdTRUE) {
        yeuCau->send(503, "application/json; charset=utf-8", "{\"loi\":\"sd_dang_ban\"}");
        return;
    }
    uint32_t cacPhien[10] = {};
    uint8_t soPhien = 0;
    File thuMuc = SD.open(THU_MUC_LOG_SD);
    if (thuMuc && thuMuc.isDirectory()) {
        File tep = thuMuc.openNextFile();
        while (tep) {
            if (tep.isDirectory()) {
                unsigned int so = 0;
                const char *ten = strrchr(tep.name(), '/');
                ten = ten == nullptr ? tep.name() : ten + 1;
                if (sscanf(ten, "phien_%u", &so) == 1) {
                    if (soPhien < 10) {
                        cacPhien[soPhien++] = so;
                    } else {
                        uint8_t nhoNhat = 0;
                        for (uint8_t i = 1; i < soPhien; ++i) {
                            if (cacPhien[i] < cacPhien[nhoNhat]) nhoNhat = i;
                        }
                        if (so > cacPhien[nhoNhat]) cacPhien[nhoNhat] = so;
                    }
                }
            }
            tep.close();
            tep = thuMuc.openNextFile();
        }
        thuMuc.close();
    } else if (thuMuc) {
        thuMuc.close();
    }
    for (uint8_t i = 0; i < soPhien; ++i) {
        for (uint8_t j = i + 1; j < soPhien; ++j) {
            if (cacPhien[j] > cacPhien[i]) {
                const uint32_t tam = cacPhien[i];
                cacPhien[i] = cacPhien[j];
                cacPhien[j] = tam;
            }
        }
    }
    JsonDocument taiLieu;
    JsonArray danhSach = taiLieu["danhSach"].to<JsonArray>();
    for (uint8_t i = 0; i < soPhien; ++i) {
        const uint32_t so = cacPhien[i];
        if (so == 0) continue;
        char tenPhien[16];
        char duongDan[96];
        snprintf(tenPhien, sizeof(tenPhien), "phien_%04lu", static_cast<unsigned long>(so));
        snprintf(duongDan, sizeof(duongDan), "%s/%s", THU_MUC_LOG_SD, tenPhien);
        File thuMucPhien = SD.open(duongDan);
        if (!thuMucPhien || !thuMucPhien.isDirectory()) {
            if (thuMucPhien) thuMucPhien.close();
            continue;
        }
        JsonObject mucPhien = danhSach.add<JsonObject>();
        mucPhien["phien"] = tenPhien;
        JsonArray cacTep = mucPhien["tep"].to<JsonArray>();
        File tep = thuMucPhien.openNextFile();
        while (tep) {
            if (!tep.isDirectory()) {
                const char *ten = strrchr(tep.name(), '/');
                ten = ten == nullptr ? tep.name() : ten + 1;
                if ((strncmp(ten, "su_kien_", 8) == 0 ||
                     strncmp(ten, "dieu_khien_", 11) == 0) &&
                    strstr(ten, ".csv") != nullptr) {
                    JsonObject mucTep = cacTep.add<JsonObject>();
                    mucTep["ten"] = ten;
                    mucTep["kichThuocByte"] = tep.size();
                }
            }
            tep.close();
            tep = thuMucPhien.openNextFile();
        }
        thuMucPhien.close();
        vTaskDelay(1);
    }
    xSemaphoreGive(mutexSd);
    String noiDung;
    serializeJson(taiLieu, noiDung);
    yeuCau->send(200, "application/json; charset=utf-8", noiDung);
}

void QuanLyLogSd::phucVuXem(AsyncWebServerRequest *yeuCau) {
    if (!xacThucAdmin(yeuCau)) return;
    bool sanSang;
    char trangThai[16];
    uint32_t conTrongMb;
    layTrangThai(sanSang, trangThai, sizeof(trangThai), conTrongMb);
    if (!sanSang || xSemaphoreTake(mutexSd, pdMS_TO_TICKS(300)) != pdTRUE) {
        yeuCau->send(503, "application/json; charset=utf-8", "{\"loi\":\"sd_dang_ban\"}");
        return;
    }
    char phienHienTaiLocal[20];
    portENTER_CRITICAL(&spinTrangThaiSd);
    strlcpy(phienHienTaiLocal, phienHienTai, sizeof(phienHienTaiLocal));
    portEXIT_CRITICAL(&spinTrangThaiSd);
    String phien = yeuCau->hasParam("phien")
        ? yeuCau->getParam("phien")->value() : String(phienHienTaiLocal);
    if (phien.length() == 0) phien = String(phienHienTaiLocal);
    String nhom = yeuCau->hasParam("nhom")
        ? yeuCau->getParam("nhom")->value() : String("su_kien");
    NhomLogSd loaiNhom;
    if (nhom == "su_kien") loaiNhom = NhomLogSd::SuKien;
    else if (nhom == "dieu_khien") loaiNhom = NhomLogSd::DieuKhien;
    else {
        xSemaphoreGive(mutexSd);
        yeuCau->send(400, "application/json; charset=utf-8", "{\"loi\":\"nhom_khong_hop_le\"}");
        return;
    }
    if (!laTenPhienHopLe(phien)) {
        xSemaphoreGive(mutexSd);
        yeuCau->send(400, "application/json; charset=utf-8", "{\"loi\":\"phien_khong_hop_le\"}");
        return;
    }
    const String tenGoc = layTenNhom(loaiNhom);
    String tenTep = yeuCau->hasParam("tep") ? yeuCau->getParam("tep")->value() : "";
    char duongDan[96];
    if (tenTep.length() == 0) {
        char duongDanPhien[96];
        snprintf(duongDanPhien, sizeof(duongDanPhien), "%s/%s",
                 THU_MUC_LOG_SD, phien.c_str());
        File thuMuc = SD.open(duongDanPhien);
        unsigned int indexLonNhat = 0;
        if (thuMuc && thuMuc.isDirectory()) {
            File tep = thuMuc.openNextFile();
            while (tep) {
                unsigned int index = 0;
                const char *ten = strrchr(tep.name(), '/');
                ten = ten == nullptr ? tep.name() : ten + 1;
                char mau[32];
                snprintf(mau, sizeof(mau), "%s_%%u.csv", tenGoc.c_str());
                if (!tep.isDirectory() && sscanf(ten, mau, &index) == 1 &&
                    index > indexLonNhat) {
                    indexLonNhat = index;
                    tenTep = ten;
                }
                tep.close();
                tep = thuMuc.openNextFile();
            }
            thuMuc.close();
        }
    } else {
        unsigned int index = 0;
        char mau[32];
        char kyTuDu = '\0';
        snprintf(mau, sizeof(mau), "%s_%%u.csv%%c", tenGoc.c_str());
        if (tenTep.indexOf('/') >= 0 || tenTep.indexOf('\\') >= 0 ||
            tenTep.indexOf("..") >= 0 ||
            sscanf(tenTep.c_str(), mau, &index, &kyTuDu) != 1 || index == 0) {
            xSemaphoreGive(mutexSd);
            yeuCau->send(400, "application/json; charset=utf-8", "{\"loi\":\"tep_khong_hop_le\"}");
            return;
        }
    }
    if (tenTep.length() == 0) {
        xSemaphoreGive(mutexSd);
        char headerMacDinh[256];
        strlcpy(headerMacDinh, layHeader(loaiNhom), sizeof(headerMacDinh));
        char *cotMacDinh[24];
        uint8_t soCotMacDinh = 0;
        tachDongCsv(headerMacDinh, cotMacDinh, soCotMacDinh, 24);
        JsonDocument taiLieuRong;
        taiLieuRong["phien"] = phien;
        taiLieuRong["tep"] = "";
        JsonArray cacCotRong = taiLieuRong["cot"].to<JsonArray>();
        for (uint8_t i = 0; i < soCotMacDinh; ++i) {
            cacCotRong.add(cotMacDinh[i]);
        }
        taiLieuRong["danhSach"].to<JsonArray>();
        taiLieuRong["conTroTiepTheo"] = 0;
        String noiDungRong;
        serializeJson(taiLieuRong, noiDungRong);
        yeuCau->send(200, "application/json; charset=utf-8", noiDungRong);
        return;
    }
    snprintf(duongDan, sizeof(duongDan), "%s/%s/%s",
             THU_MUC_LOG_SD, phien.c_str(), tenTep.c_str());
    File tep = SD.open(duongDan, FILE_READ);
    if (!tep) {
        xSemaphoreGive(mutexSd);
        yeuCau->send(404, "application/json; charset=utf-8", "{\"loi\":\"khong_tim_thay_tep\"}");
        return;
    }
    const uint32_t kichThuoc = tep.size();
    const char *headerChuan = layHeader(loaiNhom);
    char header[256] = {};
    uint32_t viTriDau = 0;
    if (kichThuoc > 0) {
        size_t doDaiHeader = tep.readBytesUntil('\n', header, sizeof(header) - 1);
        const uint32_t viTriSauDongDau = tep.position();
        const bool coBom = doDaiHeader >= 3 &&
            static_cast<uint8_t>(header[0]) == 0xEF &&
            static_cast<uint8_t>(header[1]) == 0xBB &&
            static_cast<uint8_t>(header[2]) == 0xBF;
        if (coBom) {
            doDaiHeader -= 3;
            memmove(header, header + 3, doDaiHeader);
        }
        header[doDaiHeader] = '\0';
        header[strcspn(header, "\r\n")] = '\0';
        if (strcmp(header, headerChuan) == 0 ||
            strncmp(header, "stt,thoi_gian,", 14) == 0) {
            viTriDau = viTriSauDongDau;
        } else {
            strlcpy(header, headerChuan, sizeof(header));
            viTriDau = coBom ? 3U : 0U;
        }
    } else {
        strlcpy(header, headerChuan, sizeof(header));
        viTriDau = 0;
    }
    char *cotHeader[24];
    uint8_t soCotHeader = 0;
    if (!tachDongCsv(header, cotHeader, soCotHeader, 24)) {
        tep.close();
        xSemaphoreGive(mutexSd);
        yeuCau->send(500, "application/json; charset=utf-8", "{\"loi\":\"header_csv_khong_hop_le\"}");
        return;
    }
    JsonDocument taiLieu;
    taiLieu["phien"] = phien;
    taiLieu["tep"] = tenTep;
    JsonArray cacCot = taiLieu["cot"].to<JsonArray>();
    int8_t cotMuc = -1;
    int8_t cotIp = -1;
    for (uint8_t i = 0; i < soCotHeader; ++i) {
        cacCot.add(cotHeader[i]);
        if (strcmp(cotHeader[i], "muc") == 0) cotMuc = i;
        if (strcmp(cotHeader[i], "ip") == 0) cotIp = i;
    }
    JsonArray danhSach = taiLieu["danhSach"].to<JsonArray>();
    const String mucCanLoc = yeuCau->hasParam("muc") ? yeuCau->getParam("muc")->value() : "";
    const String ipCanLoc = yeuCau->hasParam("ip") ? yeuCau->getParam("ip")->value() : "";
    const String tuKhoa = yeuCau->hasParam("tuKhoa") ? yeuCau->getParam("tuKhoa")->value() : "";
    uint16_t gioiHan = yeuCau->hasParam("gioiHan")
        ? static_cast<uint16_t>(yeuCau->getParam("gioiHan")->value().toInt()) : 30;
    gioiHan = constrain(gioiHan, 1, 50);
    uint32_t viTri = kichThuoc;
    if (yeuCau->hasParam("conTro")) {
        const uint32_t cursor = strtoul(yeuCau->getParam("conTro")->value().c_str(), nullptr, 10);
        if (cursor > 0 && cursor < kichThuoc) viTri = cursor;
    }
    const uint32_t gioiHanQuetByte = 32768;
    uint32_t daQuetByte = 0;
    char dongCsv[256];
    size_t doDaiDong = 0;
    bool dongQuaDai = false;
    uint32_t conTroTiepTheo = 0;
    bool tiepTuc = true;
    bool daQuetHetDauTep = viTri <= viTriDau;

    auto xuLyDongDaDoc = [&](uint32_t viTriBatDauDong) {
        if (doDaiDong > 0 && !dongQuaDai && danhSach.size() < gioiHan) {
            for (size_t trai = 0, phai = doDaiDong - 1; trai < phai; ++trai, --phai) {
                const char tam = dongCsv[trai];
                dongCsv[trai] = dongCsv[phai];
                dongCsv[phai] = tam;
            }
            dongCsv[doDaiDong] = '\0';
            char banSao[sizeof(dongCsv)];
            strlcpy(banSao, dongCsv, sizeof(banSao));
            char *cacCotDong[24];
            uint8_t soCot = 0;
            const bool hopLe = tachDongCsv(banSao, cacCotDong, soCot, 24);
            bool khop = hopLe && soCot == soCotHeader;
            if (khop && mucCanLoc.length() && cotMuc >= 0)
                khop = mucCanLoc.equalsIgnoreCase(cacCotDong[cotMuc]);
            if (khop && ipCanLoc.length() && cotIp >= 0)
                khop = strcasestr(cacCotDong[cotIp], ipCanLoc.c_str()) != nullptr;
            if (khop && tuKhoa.length())
                khop = strcasestr(dongCsv, tuKhoa.c_str()) != nullptr;
            if (khop) {
                JsonArray hang = danhSach.add<JsonArray>();
                for (uint8_t c = 0; c < soCot; ++c) hang.add(cacCotDong[c]);
                conTroTiepTheo = viTriBatDauDong;
            }
        }
        doDaiDong = 0;
        dongQuaDai = false;
    };

    while (viTri > viTriDau && danhSach.size() < gioiHan &&
           tiepTuc && daQuetByte < gioiHanQuetByte) {
        const uint32_t byteConLai = gioiHanQuetByte - daQuetByte;
        if (byteConLai == 0) break;
        const uint32_t kichThuocChunk =
            viTri - viTriDau > sizeof(boDemDoc) ? sizeof(boDemDoc) :
            viTri - viTriDau;
        const uint32_t kichThuocDoc =
            kichThuocChunk > byteConLai ? byteConLai : kichThuocChunk;
        const uint32_t batDau = viTri - kichThuocDoc;
        if (!tep) {
            tep = SD.open(duongDan, FILE_READ);
            if (!tep || !tep.seek(batDau)) {
                if (tep) tep.close();
                break;
            }
        }
        if (!tep.seek(batDau)) break;
        const size_t soByte = tep.read(boDemDoc, kichThuocDoc);
        if (soByte == 0) break;
        viTri = batDau;
        daQuetByte += static_cast<uint32_t>(soByte);
        for (int32_t i = static_cast<int32_t>(soByte) - 1; i >= 0 && danhSach.size() < gioiHan; --i) {
            const uint32_t viTriByte = batDau + static_cast<uint32_t>(i);
            if (viTriByte < viTriDau) {
                tiepTuc = false;
                daQuetHetDauTep = true;
                break;
            }
            const char kyTu = static_cast<char>(boDemDoc[i]);
            if (kyTu == '\r') continue;
            if (kyTu == '\n') {
                xuLyDongDaDoc(viTriByte + 1);
                if (viTriByte == viTriDau) {
                    tiepTuc = false;
                    daQuetHetDauTep = true;
                    break;
                }
            } else if (doDaiDong < sizeof(dongCsv) - 1) {
                dongCsv[doDaiDong++] = kyTu;
            } else {
                dongQuaDai = true;
            }
        }
        if (viTri <= viTriDau && danhSach.size() < gioiHan && tiepTuc) {
            xuLyDongDaDoc(viTriDau);
            daQuetHetDauTep = true;
        }
    }
    if (tep) tep.close();
    xSemaphoreGive(mutexSd);
    if (daQuetHetDauTep) {
        conTroTiepTheo = 0;
    } else if (conTroTiepTheo == 0) {
        conTroTiepTheo = viTri;
    }
    taiLieu["conTroTiepTheo"] = conTroTiepTheo;
    String noiDung;
    serializeJson(taiLieu, noiDung);
    yeuCau->send(200, "application/json; charset=utf-8", noiDung);
}

void QuanLyLogSd::phucVuTai(AsyncWebServerRequest *yeuCau) {
    if (!xacThucAdmin(yeuCau)) return;
    char phienHienTaiLocal[20];
    portENTER_CRITICAL(&spinTrangThaiSd);
    strlcpy(phienHienTaiLocal, phienHienTai, sizeof(phienHienTaiLocal));
    portEXIT_CRITICAL(&spinTrangThaiSd);
    String phien = yeuCau->hasParam("phien")
        ? yeuCau->getParam("phien")->value() : String(phienHienTaiLocal);
    String tenTep = yeuCau->hasParam("tep") ? yeuCau->getParam("tep")->value() : "";
    bool tenTepHopLe = false;
    const char *cacNhom[] = {"su_kien", "dieu_khien"};
    for (const char *nhom : cacNhom) {
        char mau[32];
        unsigned int index = 0;
        char kyTuDu = '\0';
        snprintf(mau, sizeof(mau), "%s_%%u.csv%%c", nhom);
        if (sscanf(tenTep.c_str(), mau, &index, &kyTuDu) == 1 && index > 0) {
            tenTepHopLe = true;
            break;
        }
    }
    if (!laTenPhienHopLe(phien) || !tenTepHopLe ||
        tenTep.indexOf('/') >= 0 || tenTep.indexOf('\\') >= 0 ||
        tenTep.indexOf("..") >= 0 || !tenTep.endsWith(".csv")) {
        yeuCau->send(400, "application/json; charset=utf-8", "{\"loi\":\"duong_dan_khong_hop_le\"}");
        return;
    }
    char duongDan[96];
    snprintf(duongDan, sizeof(duongDan), "%s/%s/%s",
             THU_MUC_LOG_SD, phien.c_str(), tenTep.c_str());
    bool sanSang;
    char trangThai[16];
    uint32_t conTrongMb;
    layTrangThai(sanSang, trangThai, sizeof(trangThai), conTrongMb);
    if (!sanSang || xSemaphoreTake(mutexSd, pdMS_TO_TICKS(300)) != pdTRUE) {
        yeuCau->send(503, "application/json; charset=utf-8", "{\"loi\":\"sd_dang_ban\"}");
        return;
    }
    File tep = SD.open(duongDan, FILE_READ);
    const bool tonTai = static_cast<bool>(tep);
    if (tep) tep.close();
    xSemaphoreGive(mutexSd);
    if (!tonTai) {
        yeuCau->send(404, "application/json; charset=utf-8", "{\"loi\":\"khong_tim_thay_tep\"}");
        return;
    }
    const String duongDanCopy(duongDan);
    const String tenTai = phien + "_" + tenTep;
    AsyncWebServerResponse *phanHoi = yeuCau->beginChunkedResponse(
        "text/csv; charset=utf-8",
        [this, duongDanCopy](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
            bool sanSangCallback;
            char trangThaiCallback[16];
            uint32_t conTrongMbCallback;
            layTrangThai(sanSangCallback, trangThaiCallback,
                        sizeof(trangThaiCallback), conTrongMbCallback);
            if (!sanSangCallback ||
                xSemaphoreTake(mutexSd, pdMS_TO_TICKS(300)) != pdTRUE) return 0;
            File tepDoc = SD.open(duongDanCopy.c_str(), FILE_READ);
            size_t soByte = 0;
            if (tepDoc && tepDoc.seek(index)) soByte = tepDoc.read(buffer, maxLen);
            if (tepDoc) tepDoc.close();
            xSemaphoreGive(mutexSd);
            return soByte;
        });
    char contentDisposition[128];
    snprintf(contentDisposition, sizeof(contentDisposition),
             "attachment; filename=\"%s\"", tenTai.c_str());
    phanHoi->addHeader("Content-Disposition", contentDisposition);
    yeuCau->send(phanHoi);
}

void QuanLyLogSd::phucVuXoaPhien(AsyncWebServerRequest *yeuCau) {
    if (!xacThucAdmin(yeuCau)) return;
    if (!yeuCau->hasParam("phien")) {
        yeuCau->send(400, "application/json; charset=utf-8", "{\"loi\":\"thieu_phien\"}");
        return;
    }
    const String phien = yeuCau->getParam("phien")->value();
    char phienHienTaiLocal[20];
    portENTER_CRITICAL(&spinTrangThaiSd);
    strlcpy(phienHienTaiLocal, phienHienTai, sizeof(phienHienTaiLocal));
    portEXIT_CRITICAL(&spinTrangThaiSd);
    if (!laTenPhienHopLe(phien) || phien == phienHienTaiLocal) {
        yeuCau->send(400, "application/json; charset=utf-8", "{\"loi\":\"khong_the_xoa_phien\"}");
        return;
    }
    bool sanSang;
    char trangThai[16];
    uint32_t conTrongMb;
    layTrangThai(sanSang, trangThai, sizeof(trangThai), conTrongMb);
    if (!sanSang || xSemaphoreTake(mutexSd, pdMS_TO_TICKS(300)) != pdTRUE) {
        yeuCau->send(503, "application/json; charset=utf-8", "{\"loi\":\"sd_dang_ban\"}");
        return;
    }
    char duongDan[96];
    snprintf(duongDan, sizeof(duongDan), "%s/%s", THU_MUC_LOG_SD, phien.c_str());
    const bool thanhCong = xoaPhienLog(duongDan);
    xSemaphoreGive(mutexSd);
    yeuCau->send(thanhCong ? 200 : 404, "application/json; charset=utf-8",
                 thanhCong ? "{\"thanhCong\":true}" : "{\"loi\":\"khong_xoa_duoc_phien\"}");
}
