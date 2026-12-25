"use strict";

const GOC_VO_LANG_TOI_DA = 135;
const HEADER_LOG_MAC_DINH = {
  su_kien: ["stt", "thoi_gian", "uptime_ms", "muc", "nhom", "su_kien", "ip", "vai_tro", "chi_tiet", "ram_trong"],
  dieu_khien: ["stt", "thoi_gian", "uptime_ms", "muc", "su_kien", "ip", "cap_so", "ga", "lai", "xoay", "goc_servo", "chi_tiet"]
};

const phanTu = {
  trangThaiKetNoi: document.getElementById("trangThaiKetNoi"),
  trangThaiSd: document.getElementById("trangThaiSd"),
  cheDoMang: document.getElementById("cheDoMang"),
  hienThiPing: document.getElementById("hienThiPing"),
  vaiTroHienThi: document.getElementById("vaiTroHienThi"),
  chuLaiHienThi: document.getElementById("chuLaiHienThi"),
  nutDoiQuyen: document.getElementById("nutDoiQuyen"),
  nutNhanQuyen: document.getElementById("nutNhanQuyen"),
  nutChiemQuyen: document.getElementById("nutChiemQuyen"),
  nutNhaQuyen: document.getElementById("nutNhaQuyen"),
  nutToanManHinh: document.getElementById("nutToanManHinh"),
  nutEstop: document.getElementById("nutEstop"),
  nutNhatKy: document.getElementById("nutNhatKy"),
  trangThaiRobot: document.getElementById("trangThaiRobot"),
  tocDoTrungBinh: document.getElementById("tocDoTrungBinh"),
  kimDongHo: document.getElementById("kimDongHo"),
  tocDoTrai: document.getElementById("tocDoTrai"),
  tocDoPhai: document.getElementById("tocDoPhai"),
  pwmTrai: document.getElementById("pwmTrai"),
  pwmPhai: document.getElementById("pwmPhai"),
  gocServo: document.getElementById("gocServo"),
  cangTrai: document.getElementById("cangTrai"),
  cangPhai: document.getElementById("cangPhai"),
  nutCaiDat: document.getElementById("nutCaiDat"),
  thongBaoNgan: document.getElementById("thongBaoNgan"),
  lopDangNhap: document.getElementById("lopDangNhap"),
  bieuMauDangNhap: document.getElementById("bieuMauDangNhap"),
  chonVaiTro: document.getElementById("chonVaiTro"),
  nhanMaPin: document.getElementById("nhanMaPin"),
  maPin: document.getElementById("maPin"),
  nutKetNoi: document.getElementById("nutKetNoi"),
  nutHuyDangNhap: document.getElementById("nutHuyDangNhap"),
  lopCaiDat: document.getElementById("lopCaiDat"),
  bieuMauCaiDat: document.getElementById("bieuMauCaiDat"),
  nutDongCaiDat: document.getElementById("nutDongCaiDat"),
  lopNhatKy: document.getElementById("lopNhatKy"),
  nutDongNhatKy: document.getElementById("nutDongNhatKy"),
  thongTinNhatKy: document.getElementById("thongTinNhatKy"),
  chonPhienLog: document.getElementById("chonPhienLog"),
  chonTepLog: document.getElementById("chonTepLog"),
  locMucLog: document.getElementById("locMucLog"),
  locIpLog: document.getElementById("locIpLog"),
  locTuKhoaLog: document.getElementById("locTuKhoaLog"),
  nutTaiLaiLog: document.getElementById("nutTaiLaiLog"),
  nutTaiCsvLog: document.getElementById("nutTaiCsvLog"),
  nutCuHonLog: document.getElementById("nutCuHonLog"),
  nutMoiNhatLog: document.getElementById("nutMoiNhatLog"),
  dauBangLog: document.getElementById("dauBangLog"),
  thanBangLog: document.getElementById("thanBangLog"),
  loiNhatKy: document.getElementById("loiNhatKy"),
  heSoTrai: document.getElementById("heSoTrai"),
  heSoPhai: document.getElementById("heSoPhai"),
  gocKepAnToan: document.getElementById("gocKepAnToan"),
  gocMoAnToan: document.getElementById("gocMoAnToan"),
  vungToast: document.getElementById("vungToast"),
  giaTriGa: document.getElementById("giaTriGa"),
  giaTriLai: document.getElementById("giaTriLai"),
  giaTriLaiPhu: document.getElementById("giaTriLaiPhu"),
  giaTriXoay: document.getElementById("giaTriXoay"),
  giaTriGap: document.getElementById("giaTriGap"),
  nutKieuVoLang: document.getElementById("nutKieuVoLang"),
  nutKieuThanhNgang: document.getElementById("nutKieuThanhNgang"),
  ghiChuLai: document.getElementById("ghiChuLai"),
  canGa: document.getElementById("canGa"),
  canLai: document.getElementById("canLai"),
  canXoay: document.getElementById("canXoay"),
  canGap: document.getElementById("canGap"),
  bieuTuongVoLang: document.getElementById("bieuTuongVoLang")
};

const trangThaiDieuKhien = {
  socket: null,
  vaiTro: "",
  vaiTroYeuCau: "",
  maPinDangDung: "",
  maPinAdminDaNhap: "",
  idClient: "",
  idNguoiDangDieuKhien: null,
  trangThai: "KHOI_DONG",
  cheDoMang: "—",
  tocDoTrai: 0,
  tocDoPhai: 0,
  pwmTrai: 0,
  pwmPhai: 0,
  gocServoHienTai: 45,
  capSo: 2,
  msTuNhipTimCuoi: 0,
  dungKhanCap: false,
  sdSanSang: false,
  trangThaiSd: "KHONG_CO_THE",
  nhomLog: "su_kien",
  dangTaiNhatKy: false,
  maYeuCauLog: 0,
  conTroLog: 0,
  conTroTiepTheoLog: 0,
  cacTepLog: [],
  ga: 0,
  lai: 0,
  xoay: 0,
  vanTocGap: 0,
  gocVoLang: 0,
  gocPointerVoLangTruoc: null,
  daChonVaiTro: false,
  dangDoiQuyen: false,
  vaiTroChoKetNoi: "",
  maPinChoKetNoi: "",
  boHenGioKetNoiLai: 0,
  boHenGioGuiDieuKhien: 0,
  thoiDiemGuiDieuKhien: 0,
  lanGuiNhipCuoi: 0,
  cacPointer: new Map(),
  cacPhimDangNhan: new Set(),
  cacTimerToast: new Set()
};

const cacTruc = {
  ga: { phanTu: phanTu.canGa, kieu: "doc" },
  lai: { phanTu: phanTu.canLai, kieu: "vo_lang" },
  xoay: { phanTu: phanTu.canXoay, kieu: "ngang" },
  vanTocGap: { phanTu: phanTu.canGap, kieu: "doc" }
};

function laSocketMo() {
  return trangThaiDieuKhien.socket !== null &&
    trangThaiDieuKhien.socket.readyState === WebSocket.OPEN;
}

function laAdmin() {
  return trangThaiDieuKhien.vaiTro === "QUAN_TRI";
}

function dangLaChuLai() {
  return trangThaiDieuKhien.idClient !== "" &&
    trangThaiDieuKhien.idNguoiDangDieuKhien !== null &&
    String(trangThaiDieuKhien.idNguoiDangDieuKhien) === String(trangThaiDieuKhien.idClient);
}

function coTheDieuKhien() {
  return laSocketMo() &&
    trangThaiDieuKhien.idClient !== "" &&
    dangLaChuLai() &&
    (trangThaiDieuKhien.vaiTro === "QUAN_TRI" ||
      trangThaiDieuKhien.vaiTro === "DIEU_KHIEN") &&
    !trangThaiDieuKhien.dungKhanCap;
}

function tenVaiTro(vaiTro) {
  const ten = {
    QUAN_TRI: "Quản trị",
    DIEU_KHIEN: "Điều khiển",
    XEM: "Xem trực tiếp",
    XEM_CHO_QUYEN: "Chờ quyền lái"
  };
  return ten[vaiTro] || "Chưa đăng nhập";
}

function hienThiToast(thongDiep, loai) {
  phanTu.thongBaoNgan.textContent = thongDiep;
  const hopToast = document.createElement("div");
  hopToast.className = "toast" + (loai ? " " + loai : "");
  hopToast.textContent = thongDiep;
  phanTu.vungToast.appendChild(hopToast);

  while (phanTu.vungToast.children.length > 3) {
    phanTu.vungToast.firstElementChild.remove();
  }

  const boHen = window.setTimeout(function () {
    hopToast.remove();
    trangThaiDieuKhien.cacTimerToast.delete(boHen);
  }, 4200);
  trangThaiDieuKhien.cacTimerToast.add(boHen);
}

function guiJson(duLieu) {
  if (!laSocketMo()) {
    return false;
  }
  trangThaiDieuKhien.socket.send(JSON.stringify(duLieu));
  return true;
}

function capNhatTrangThaiKetNoi(chu, lop) {
  phanTu.trangThaiKetNoi.textContent = chu;
  phanTu.trangThaiKetNoi.className = "nhan-trang-thai " + lop;
}

function capNhatHud() {
  const laKetNoi = laSocketMo();
  if (laKetNoi && trangThaiDieuKhien.idClient !== "") {
    capNhatTrangThaiKetNoi("Đã kết nối", "dang-noi");
  } else if (laKetNoi) {
    capNhatTrangThaiKetNoi("Đang xác thực", "dang-ket-noi");
  } else if (trangThaiDieuKhien.daChonVaiTro) {
    capNhatTrangThaiKetNoi("Đang kết nối lại", "dang-ket-noi");
  } else {
    capNhatTrangThaiKetNoi("Chưa kết nối", "dang-ngat");
  }

  phanTu.cheDoMang.textContent = trangThaiDieuKhien.cheDoMang || "—";
  const mauSd = trangThaiDieuKhien.trangThaiSd === "SAN_SANG"
    ? "dang-noi"
    : trangThaiDieuKhien.trangThaiSd === "DAY"
      ? "dang-ket-noi"
      : "dang-ngat";
  phanTu.trangThaiSd.textContent = "SD: " +
    (trangThaiDieuKhien.trangThaiSd === "SAN_SANG" ? "sẵn sàng" :
      trangThaiDieuKhien.trangThaiSd === "DAY" ? "đầy" :
        trangThaiDieuKhien.trangThaiSd === "LOI_GHI" ? "lỗi ghi" :
          trangThaiDieuKhien.trangThaiSd === "LOI_MOUNT" ? "lỗi mount" : "chưa nhận");
  phanTu.trangThaiSd.className = "nhan-trang-thai " + mauSd;
  phanTu.vaiTroHienThi.textContent = tenVaiTro(trangThaiDieuKhien.vaiTro);
  phanTu.chuLaiHienThi.textContent = trangThaiDieuKhien.idNguoiDangDieuKhien === null
    ? "Trống"
    : String(trangThaiDieuKhien.idNguoiDangDieuKhien);

  const choNhanQuyen = trangThaiDieuKhien.vaiTro === "XEM_CHO_QUYEN" &&
    trangThaiDieuKhien.idNguoiDangDieuKhien === null;

  phanTu.nutNhanQuyen.classList.toggle("an", !choNhanQuyen);
  phanTu.nutChiemQuyen.classList.toggle("an", !(laAdmin() && !dangLaChuLai()));
  phanTu.nutNhaQuyen.classList.toggle("an", !dangLaChuLai());
  phanTu.nutCaiDat.disabled = !laKetNoi || !laAdmin();
  phanTu.nutNhatKy.classList.toggle("an", !laAdmin());
  phanTu.nutNhatKy.disabled = !laKetNoi || !laAdmin();

  if (trangThaiDieuKhien.dungKhanCap) {
    phanTu.nutEstop.textContent = "Mở khóa (Admin)";
    phanTu.nutEstop.classList.add("dang-khoa");
    phanTu.nutEstop.disabled = !laKetNoi || !laAdmin();
  } else {
    phanTu.nutEstop.textContent = "Dừng khẩn cấp";
    phanTu.nutEstop.classList.remove("dang-khoa");
    phanTu.nutEstop.disabled = !laKetNoi || !(laAdmin() || dangLaChuLai());
  }

  const moDieuKhien = coTheDieuKhien();
  Object.keys(cacTruc).forEach(function (tenTruc) {
    cacTruc[tenTruc].phanTu.classList.toggle("khoa-dieu-khien", !moDieuKhien);
    cacTruc[tenTruc].phanTu.setAttribute("aria-disabled", moDieuKhien ? "false" : "true");
  });
  document.querySelectorAll(".nut-cap-so").forEach(function (nut) {
    nut.disabled = !moDieuKhien;
  });
}

function capNhatPing(doTre) {
  phanTu.hienThiPing.textContent = "Ping " + doTre + " ms";
  phanTu.hienThiPing.className = "ping " +
    (doTre < 100 ? "ping-xanh" : doTre < 500 ? "ping-vang" : "ping-do");
  phanTu.hienThiPing.title = "RTT đo bằng Pong; heartbeat cuối cách đây " +
    trangThaiDieuKhien.msTuNhipTimCuoi + " ms.";
}

function capNhatTrangThaiRobot() {
  const ten = {
    KHOI_DONG: "ĐANG KHỞI ĐỘNG",
    CHO_LENH: "CHỜ LỆNH",
    DANG_HOAT_DONG: "ĐANG HOẠT ĐỘNG",
    MAT_KET_NOI: "MẤT KẾT NỐI",
    DUNG_KHAN_CAP: "DỪNG KHẨN CẤP"
  };
  phanTu.trangThaiRobot.textContent = ten[trangThaiDieuKhien.trangThai] ||
    trangThaiDieuKhien.trangThai;
  phanTu.trangThaiRobot.className = "nhan-trang-thai " +
    (trangThaiDieuKhien.dungKhanCap || trangThaiDieuKhien.trangThai === "DUNG_KHAN_CAP"
      ? "dang-estop"
      : trangThaiDieuKhien.trangThai === "DANG_HOAT_DONG"
        ? "dang-hoat-dong"
        : trangThaiDieuKhien.trangThai === "MAT_KET_NOI"
          ? "dang-mat-ket-noi"
          : "dang-cho");
}

function capNhatDongHo() {
  const tocDo = Math.round(Math.max(
    Math.abs(trangThaiDieuKhien.tocDoTrai),
    Math.abs(trangThaiDieuKhien.tocDoPhai)
  ));
  phanTu.tocDoTrungBinh.textContent = String(tocDo);
  phanTu.kimDongHo.style.transform = "rotate(" + (-90 + tocDo * 1.8) + "deg)";
  phanTu.tocDoTrai.textContent = Math.round(trangThaiDieuKhien.tocDoTrai) + "%";
  phanTu.tocDoPhai.textContent = Math.round(trangThaiDieuKhien.tocDoPhai) + "%";
  phanTu.pwmTrai.textContent = String(trangThaiDieuKhien.pwmTrai);
  phanTu.pwmPhai.textContent = String(trangThaiDieuKhien.pwmPhai);
  phanTu.gocServo.textContent = trangThaiDieuKhien.gocServoHienTai.toFixed(1) + "°";

  const doMo = Math.max(0, Math.min(1,
    trangThaiDieuKhien.gocServoHienTai / 90));
  const dauTrai = 117 - doMo * 34;
  const dauPhai = 123 + doMo * 34;
  phanTu.cangTrai.setAttribute("d",
    "M112 52L" + dauTrai.toFixed(1) + " 92L" + (dauTrai + 11).toFixed(1) + " 102");
  phanTu.cangPhai.setAttribute("d",
    "M128 52L" + dauPhai.toFixed(1) + " 92L" + (dauPhai - 11).toFixed(1) + " 102");
}

function layGiaTriTruc(tenTruc) {
  return trangThaiDieuKhien[tenTruc];
}

function datGiaTriTruc(tenTruc, giaTri, guiNgay) {
  if (!Object.prototype.hasOwnProperty.call(cacTruc, tenTruc)) {
    return;
  }
  const giaTriMoi = Math.max(-100, Math.min(100, Math.round(giaTri)));
  if (trangThaiDieuKhien[tenTruc] === giaTriMoi) {
    return;
  }
  trangThaiDieuKhien[tenTruc] = giaTriMoi;
  capNhatGiaTriCanGat(tenTruc);
  capNhatHud();
  guiDieuKhien(Boolean(guiNgay));
}

function tinhHanhTrinhCan(tenTruc) {
  const phanTuCan = cacTruc[tenTruc].phanTu;
  if (cacTruc[tenTruc].kieu === "vo_lang") {
    return 0;
  }
  const tayCan = phanTuCan.querySelector(".tay-can");
  const kichThuoc = phanTuCan.getBoundingClientRect();
  if (cacTruc[tenTruc].kieu === "ngang") {
    return Math.max(0, kichThuoc.width / 2 - tayCan.offsetWidth / 2 - 1);
  }
  return Math.max(0, kichThuoc.height / 2 - tayCan.offsetHeight / 2 - 1);
}

function capNhatGiaTriCanGat(tenTruc) {
  const phanTuCan = cacTruc[tenTruc].phanTu;
  const giaTri = layGiaTriTruc(tenTruc);
  if (cacTruc[tenTruc].kieu === "vo_lang") {
    const dangKeoVoLang = Array.from(trangThaiDieuKhien.cacPointer.values()).includes("lai");
    const gocHienThi = dangKeoVoLang
      ? trangThaiDieuKhien.gocVoLang
      : giaTri / 100 * GOC_VO_LANG_TOI_DA;
    trangThaiDieuKhien.gocVoLang = gocHienThi;
    phanTu.bieuTuongVoLang.style.transform = "rotate(" + gocHienThi + "deg)";
    phanTuCan.setAttribute("aria-valuenow", String(giaTri));
    phanTu.giaTriLai.textContent = String(giaTri);
    phanTu.giaTriLaiPhu.textContent = String(giaTri);
    return;
  }

  const hanhTrinh = tinhHanhTrinhCan(tenTruc);
  const tayCan = phanTuCan.querySelector(".tay-can");
  if (cacTruc[tenTruc].kieu === "ngang") {
    tayCan.style.transform = "translate3d(" + (giaTri / 100 * hanhTrinh) + "px, 0, 0)";
  } else {
    tayCan.style.transform = "translate3d(0, " + (-giaTri / 100 * hanhTrinh) + "px, 0)";
  }
  phanTuCan.setAttribute("aria-valuenow", String(giaTri));

  if (tenTruc === "ga") {
    phanTu.giaTriGa.textContent = String(giaTri);
  } else if (tenTruc === "lai") {
    phanTu.giaTriLai.textContent = String(giaTri);
    phanTu.giaTriLaiPhu.textContent = String(giaTri);
  } else if (tenTruc === "xoay") {
    phanTu.giaTriXoay.textContent = String(giaTri);
  } else if (tenTruc === "vanTocGap") {
    phanTu.giaTriGap.textContent = String(giaTri);
  }
}

function guiDieuKhien(guiNgay) {
  if (!coTheDieuKhien()) {
    return;
  }
  if (trangThaiDieuKhien.boHenGioGuiDieuKhien !== 0) {
    window.clearTimeout(trangThaiDieuKhien.boHenGioGuiDieuKhien);
    trangThaiDieuKhien.boHenGioGuiDieuKhien = 0;
  }

  const thoiGianHienTai = performance.now();
  const thoiGianCho = 45 - (thoiGianHienTai - trangThaiDieuKhien.thoiDiemGuiDieuKhien);
  if (!guiNgay && thoiGianCho > 0) {
    trangThaiDieuKhien.boHenGioGuiDieuKhien = window.setTimeout(function () {
      trangThaiDieuKhien.boHenGioGuiDieuKhien = 0;
      guiDieuKhien(true);
    }, thoiGianCho);
    return;
  }

  const daGui = guiJson({
    loai: "dieu_khien",
    ga: Math.round(trangThaiDieuKhien.ga),
    lai: Math.round(trangThaiDieuKhien.lai),
    xoay: Math.round(trangThaiDieuKhien.xoay),
    vanTocGap: Math.round(trangThaiDieuKhien.vanTocGap),
    capSo: Math.round(trangThaiDieuKhien.capSo)
  });
  if (daGui) {
    trangThaiDieuKhien.thoiDiemGuiDieuKhien = thoiGianHienTai;
  }
}

function guiNhipTim() {
  if (!laSocketMo()) {
    return;
  }
  const thoiGianGuiMs = Math.floor(performance.now()) >>> 0;
  trangThaiDieuKhien.lanGuiNhipCuoi = performance.now();
  guiJson({
    loai: "nhip_tim",
    thoiGianGuiMs: thoiGianGuiMs
  });
}

function capNhatTheoTrangThai(duLieu) {
  trangThaiDieuKhien.sdSanSang = duLieu.sdSanSang === true;
  trangThaiDieuKhien.trangThaiSd =
    typeof duLieu.trangThaiSd === "string" ? duLieu.trangThaiSd : "KHONG_CO_THE";
  if (typeof duLieu.trangThai === "string") {
    trangThaiDieuKhien.trangThai = duLieu.trangThai;
  }
  if (typeof duLieu.cheDoMang === "string") {
    trangThaiDieuKhien.cheDoMang = duLieu.cheDoMang;
  }
  if (Object.prototype.hasOwnProperty.call(duLieu, "idNguoiDangDieuKhien")) {
    const idChuLaiTruoc = trangThaiDieuKhien.idNguoiDangDieuKhien;
    trangThaiDieuKhien.idNguoiDangDieuKhien =
      duLieu.idNguoiDangDieuKhien === null
        ? null
        : String(duLieu.idNguoiDangDieuKhien);
    if (trangThaiDieuKhien.vaiTro === "DIEU_KHIEN" &&
        idChuLaiTruoc === trangThaiDieuKhien.idClient &&
        trangThaiDieuKhien.idNguoiDangDieuKhien !== trangThaiDieuKhien.idClient) {
      trangThaiDieuKhien.vaiTro = "XEM";
      dungTatCaCanGat(false, false);
    }
  }
  if (Number.isFinite(Number(duLieu.tocDoTrai))) {
    trangThaiDieuKhien.tocDoTrai = Number(duLieu.tocDoTrai);
  }
  if (Number.isFinite(Number(duLieu.tocDoPhai))) {
    trangThaiDieuKhien.tocDoPhai = Number(duLieu.tocDoPhai);
  }
  if (Number.isFinite(Number(duLieu.pwmTrai))) {
    trangThaiDieuKhien.pwmTrai = Number(duLieu.pwmTrai);
  }
  if (Number.isFinite(Number(duLieu.pwmPhai))) {
    trangThaiDieuKhien.pwmPhai = Number(duLieu.pwmPhai);
  }
  if (Number.isFinite(Number(duLieu.gocServoHienTai))) {
    trangThaiDieuKhien.gocServoHienTai = Number(duLieu.gocServoHienTai);
  }
  if (Number.isInteger(Number(duLieu.capSo))) {
    trangThaiDieuKhien.capSo = Number(duLieu.capSo);
    document.querySelectorAll(".nut-cap-so").forEach(function (nut) {
      nut.classList.toggle("dang-chon", Number(nut.dataset.capSo) === trangThaiDieuKhien.capSo);
    });
  }
  if (Number.isFinite(Number(duLieu.msTuNhipTimCuoi))) {
    trangThaiDieuKhien.msTuNhipTimCuoi = Number(duLieu.msTuNhipTimCuoi);
  }
  trangThaiDieuKhien.dungKhanCap = duLieu.dungKhanCap === true;

  if (trangThaiDieuKhien.dungKhanCap) {
    dungTatCaCanGat(true, false);
  }

  capNhatHud();
  capNhatTrangThaiRobot();
  capNhatDongHo();
}

function xuLyXacThucKetQua(duLieu) {
  if (duLieu.thanhCong !== true) {
    phanTu.lopDangNhap.classList.remove("an");
    if (trangThaiDieuKhien.vaiTroYeuCau !== "XEM") {
      phanTu.maPin.focus();
    }
    hienThiToast("Xác thực thất bại: " + (duLieu.ma || "không rõ nguyên nhân") + ".", "loi");
    return;
  }

  trangThaiDieuKhien.idClient = String(duLieu.idClient || "");
  trangThaiDieuKhien.vaiTro = duLieu.vaiTroDuocCap || "";
  trangThaiDieuKhien.idNguoiDangDieuKhien =
    duLieu.idNguoiDangDieuKhien === null ||
    typeof duLieu.idNguoiDangDieuKhien === "undefined"
      ? null
      : String(duLieu.idNguoiDangDieuKhien);
  trangThaiDieuKhien.maPinAdminDaNhap = laAdmin()
    ? trangThaiDieuKhien.maPinDangDung
    : "";
  trangThaiDieuKhien.dangDoiQuyen = false;
  phanTu.lopDangNhap.classList.add("an");
  phanTu.maPin.value = "";
  hienThiToast(
    duLieu.ma === "dang_co_nguoi_dieu_khien"
      ? "Đang có người lái. Bạn đang ở chế độ chờ quyền."
      : "Đã xác thực vai trò " + tenVaiTro(trangThaiDieuKhien.vaiTro) + ".",
    "thanh-cong"
  );
  capNhatHud();
}

function xuLyThongDiep(duLieu) {
  if (!duLieu || typeof duLieu !== "object" || typeof duLieu.loai !== "string") {
    hienThiToast("Robot gửi về một gói dữ liệu không đúng định dạng.", "loi");
    return;
  }

  if (duLieu.loai === "xac_thuc_ket_qua") {
    xuLyXacThucKetQua(duLieu);
  } else if (duLieu.loai === "pong") {
    if (Number.isFinite(Number(duLieu.thoiGianGuiMs))) {
      const thoiGianGuiMs = Number(duLieu.thoiGianGuiMs);
      const doTre = (Math.floor(performance.now()) >>> 0) - thoiGianGuiMs;
      if (doTre >= 0) {
        capNhatPing(doTre);
      }
    }
  } else if (duLieu.loai === "trang_thai") {
    capNhatTheoTrangThai(duLieu);
  } else if (duLieu.loai === "thong_bao") {
    if (duLieu.ma === "phien_da_trong") {
      trangThaiDieuKhien.idNguoiDangDieuKhien = null;
      if (trangThaiDieuKhien.vaiTro === "DIEU_KHIEN") {
        trangThaiDieuKhien.vaiTro = "XEM";
      }
    } else if (duLieu.ma === "mat_quyen_dieu_khien") {
      trangThaiDieuKhien.idNguoiDangDieuKhien = null;
      if (trangThaiDieuKhien.vaiTro === "DIEU_KHIEN") {
        trangThaiDieuKhien.vaiTro = "XEM";
      }
      dungTatCaCanGat(true, false);
    } else if (duLieu.ma === "duoc_cap_quyen") {
      trangThaiDieuKhien.vaiTro = "DIEU_KHIEN";
      trangThaiDieuKhien.idNguoiDangDieuKhien = trangThaiDieuKhien.idClient;
    } else if (duLieu.ma === "da_chiem_quyen" ||
        duLieu.ma === "da_co_quyen_dieu_khien") {
      trangThaiDieuKhien.idNguoiDangDieuKhien = trangThaiDieuKhien.idClient;
    }
    hienThiToast(duLieu.thongDiep || duLieu.ma || "Robot gửi thông báo.", "thanh-cong");
    capNhatHud();
  } else if (duLieu.loai === "loi") {
    hienThiToast(
      (duLieu.thongDiep || "Robot từ chối yêu cầu.") +
        (duLieu.ma ? " (" + duLieu.ma + ")" : ""),
      "loi"
    );
  } else if (duLieu.loai === "cau_hinh_ram_ket_qua") {
    if (duLieu.thanhCong === true) {
      phanTu.heSoTrai.value = Number(duLieu.heSoCanBangTrai).toFixed(2);
      phanTu.heSoPhai.value = Number(duLieu.heSoCanBangPhai).toFixed(2);
      phanTu.gocKepAnToan.value = String(duLieu.gocKepAnToan);
      phanTu.gocMoAnToan.value = String(duLieu.gocMoAnToan);
      phanTu.lopCaiDat.classList.add("an");
      hienThiToast("Đã áp dụng cấu hình tạm thời trong RAM.", "thanh-cong");
    }
  }
}

function moSocket() {
  if (!trangThaiDieuKhien.daChonVaiTro ||
      trangThaiDieuKhien.socket !== null &&
      (trangThaiDieuKhien.socket.readyState === WebSocket.OPEN ||
        trangThaiDieuKhien.socket.readyState === WebSocket.CONNECTING)) {
    return;
  }

  capNhatTrangThaiKetNoi("Đang kết nối", "dang-ket-noi");
  const giaoThuc = window.location.protocol === "https:" ? "wss://" : "ws://";
  const socketMoi = new WebSocket(giaoThuc + window.location.host + "/ws");
  trangThaiDieuKhien.socket = socketMoi;

  socketMoi.addEventListener("open", function () {
    if (trangThaiDieuKhien.socket !== socketMoi) {
      return;
    }
    const goiXacThuc = {
      loai: "xac_thuc",
      vaiTro: trangThaiDieuKhien.vaiTroYeuCau,
      thoiGianThucSec: Math.floor(Date.now() / 1000),
      muiGioPhut: -new Date().getTimezoneOffset()
    };
    if (trangThaiDieuKhien.vaiTroYeuCau !== "XEM") {
      goiXacThuc.maPin = trangThaiDieuKhien.maPinChoKetNoi;
    }
    socketMoi.send(JSON.stringify(goiXacThuc));
    trangThaiDieuKhien.lanGuiNhipCuoi = performance.now();
    capNhatHud();
  });

  socketMoi.addEventListener("message", function (suKien) {
    if (trangThaiDieuKhien.socket !== socketMoi) {
      return;
    }
    try {
      xuLyThongDiep(JSON.parse(suKien.data));
    } catch (loiPhanTich) {
      hienThiToast("Không đọc được phản hồi JSON từ robot.", "loi");
    }
  });

  socketMoi.addEventListener("error", function () {
    if (trangThaiDieuKhien.socket === socketMoi) {
      capNhatTrangThaiKetNoi("Lỗi kết nối", "dang-ngat");
    }
  });

  socketMoi.addEventListener("close", function () {
    if (trangThaiDieuKhien.socket !== socketMoi) {
      return;
    }
    phanTu.lopNhatKy.classList.add("an");
    phanTu.lopCaiDat.classList.add("an");
    trangThaiDieuKhien.socket = null;
    trangThaiDieuKhien.idClient = "";
    trangThaiDieuKhien.vaiTro = "";
    trangThaiDieuKhien.maPinAdminDaNhap = "";
    trangThaiDieuKhien.idNguoiDangDieuKhien = null;
    dungTatCaCanGat(false, false);
    capNhatHud();

    if (trangThaiDieuKhien.dangDoiQuyen) {
      trangThaiDieuKhien.vaiTroYeuCau = trangThaiDieuKhien.vaiTroChoKetNoi;
      trangThaiDieuKhien.boHenGioKetNoiLai = window.setTimeout(function () {
        trangThaiDieuKhien.boHenGioKetNoiLai = 0;
        moSocket();
      }, 120);
      return;
    }

    if (trangThaiDieuKhien.daChonVaiTro) {
      trangThaiDieuKhien.boHenGioKetNoiLai = window.setTimeout(function () {
        trangThaiDieuKhien.boHenGioKetNoiLai = 0;
        moSocket();
      }, 2000);
    }
  });
}

function capNhatTruongMaPin() {
  const canMaPin = phanTu.chonVaiTro.value !== "XEM";
  phanTu.maPin.disabled = !canMaPin;
  phanTu.maPin.required = canMaPin;
  phanTu.nhanMaPin.textContent = canMaPin ? "Mã PIN" : "Mã PIN (không cần cho vai trò xem)";
}

function moHopDangNhap() {
  if (!laSocketMo()) {
    phanTu.chonVaiTro.value = trangThaiDieuKhien.vaiTroYeuCau || "DIEU_KHIEN";
  } else if (trangThaiDieuKhien.vaiTro === "QUAN_TRI" ||
      trangThaiDieuKhien.vaiTro === "DIEU_KHIEN" ||
      trangThaiDieuKhien.vaiTro === "XEM") {
    phanTu.chonVaiTro.value = trangThaiDieuKhien.vaiTro;
  } else {
    phanTu.chonVaiTro.value = "DIEU_KHIEN";
  }
  phanTu.maPin.value = "";
  capNhatTruongMaPin();
  phanTu.nutHuyDangNhap.classList.toggle("an", !laSocketMo());
  phanTu.lopDangNhap.classList.remove("an");
  if (phanTu.chonVaiTro.value !== "XEM") {
    phanTu.maPin.focus();
  }
}

function xuLyBamGuiDangNhap(suKien) {
  suKien.preventDefault();
  const vaiTroMoi = phanTu.chonVaiTro.value;
  const maPinMoi = vaiTroMoi === "XEM" ? "" : phanTu.maPin.value.trim();
  if (vaiTroMoi !== "XEM" && maPinMoi.length === 0) {
    hienThiToast("Hãy nhập mã PIN cho vai trò đã chọn.", "loi");
    phanTu.maPin.focus();
    return;
  }

  trangThaiDieuKhien.daChonVaiTro = true;
  trangThaiDieuKhien.vaiTroChoKetNoi = vaiTroMoi;
  trangThaiDieuKhien.maPinChoKetNoi = maPinMoi;
  trangThaiDieuKhien.vaiTroYeuCau = vaiTroMoi;
  trangThaiDieuKhien.maPinDangDung = maPinMoi;

  if (laSocketMo()) {
    const socketHienTai = trangThaiDieuKhien.socket;
    const canGiaiPhongQuyen = dangLaChuLai();
    if (canGiaiPhongQuyen) {
      guiJson({ loai: "thoat_dieu_khien" });
    }
    trangThaiDieuKhien.dangDoiQuyen = true;
    trangThaiDieuKhien.idClient = "";
    trangThaiDieuKhien.vaiTro = "";
    trangThaiDieuKhien.maPinAdminDaNhap = "";
    if (canGiaiPhongQuyen) {
      window.setTimeout(function () {
        socketHienTai.close(1000, "Đổi vai trò");
      }, 80);
    } else {
      socketHienTai.close(1000, "Đổi vai trò");
    }
    capNhatHud();
    return;
  }

  trangThaiDieuKhien.dangDoiQuyen = false;
  phanTu.lopDangNhap.classList.add("an");
  if (trangThaiDieuKhien.boHenGioKetNoiLai !== 0) {
    window.clearTimeout(trangThaiDieuKhien.boHenGioKetNoiLai);
    trangThaiDieuKhien.boHenGioKetNoiLai = 0;
  }
  moSocket();
}

function dungTatCaCanGat(guiNgay, capNhatKhoa) {
  if (trangThaiDieuKhien.boHenGioGuiDieuKhien !== 0) {
    window.clearTimeout(trangThaiDieuKhien.boHenGioGuiDieuKhien);
    trangThaiDieuKhien.boHenGioGuiDieuKhien = 0;
  }

  const pointerCanTha = [];
  trangThaiDieuKhien.cacPointer.forEach(function (tenTruc, idPointer) {
    pointerCanTha.push({ id: idPointer, ten: tenTruc, phanTu: cacTruc[tenTruc].phanTu });
  });
  trangThaiDieuKhien.cacPointer.clear();
  trangThaiDieuKhien.gocVoLang = 0;
  trangThaiDieuKhien.gocPointerVoLangTruoc = null;
  pointerCanTha.forEach(function (pointer) {
    pointer.phanTu.classList.remove("dang-keo");
    if (pointer.phanTu.hasPointerCapture(pointer.id)) {
      pointer.phanTu.releasePointerCapture(pointer.id);
    }
  });
  trangThaiDieuKhien.cacPhimDangNhan.clear();

  ["ga", "lai", "xoay", "vanTocGap"].forEach(function (tenTruc) {
    trangThaiDieuKhien[tenTruc] = 0;
    capNhatGiaTriCanGat(tenTruc);
  });
  if (capNhatKhoa !== false) {
    capNhatHud();
  }
  if (guiNgay !== false) {
    guiDieuKhien(true);
  }
}

function layGocVoLangTuSuKien(suKien) {
  const khung = phanTu.canLai.getBoundingClientRect();
  const lechX = suKien.clientX - (khung.left + khung.width / 2);
  const lechY = suKien.clientY - (khung.top + khung.height / 2);
  if (Math.sqrt(lechX * lechX + lechY * lechY) < Math.min(khung.width, khung.height) * 0.18) {
    return null;
  }
  return Math.atan2(lechY, lechX) * 180 / Math.PI;
}

function layChenhLechGocVoLang(gocMoi, gocTruoc) {
  let chenhLech = gocMoi - gocTruoc;
  while (chenhLech > 180) {
    chenhLech -= 360;
  }
  while (chenhLech < -180) {
    chenhLech += 360;
  }
  return chenhLech;
}

function layGiaTriTheoViTri(tenTruc, suKien) {
  if (cacTruc[tenTruc].kieu === "vo_lang") {
    return layGiaTriTruc(tenTruc);
  }
  const phanTuCan = cacTruc[tenTruc].phanTu;
  const khung = phanTuCan.getBoundingClientRect();
  const tayCan = phanTuCan.querySelector(".tay-can");
  if (cacTruc[tenTruc].kieu === "ngang") {
    const hanhTrinh = Math.max(1, khung.width / 2 - tayCan.offsetWidth / 2 - 1);
    return Math.round((suKien.clientX - (khung.left + khung.width / 2)) / hanhTrinh * 100);
  }
  const hanhTrinh = Math.max(1, khung.height / 2 - tayCan.offsetHeight / 2 - 1);
  return Math.round(((khung.top + khung.height / 2) - suKien.clientY) / hanhTrinh * 100);
}

function xuLyPointerXuong(tenTruc, suKien) {
  if (!coTheDieuKhien() || trangThaiDieuKhien.cacPointer.has(suKien.pointerId) ||
      Array.from(trangThaiDieuKhien.cacPointer.values()).includes(tenTruc)) {
    return;
  }
  suKien.preventDefault();
  trangThaiDieuKhien.cacPointer.set(suKien.pointerId, tenTruc);
  cacTruc[tenTruc].phanTu.classList.add("dang-keo");
  try {
    cacTruc[tenTruc].phanTu.setPointerCapture(suKien.pointerId);
  } catch (loiPointer) {
    hienThiToast("Trình duyệt không hỗ trợ giữ thao tác cảm ứng này.", "loi");
    trangThaiDieuKhien.cacPointer.delete(suKien.pointerId);
    cacTruc[tenTruc].phanTu.classList.remove("dang-keo");
    return;
  }
  if (tenTruc === "lai" && cacTruc[tenTruc].kieu === "vo_lang") {
    trangThaiDieuKhien.gocPointerVoLangTruoc = layGocVoLangTuSuKien(suKien);
    return;
  }
  datGiaTriTruc(tenTruc, layGiaTriTheoViTri(tenTruc, suKien), false);
}

function xuLyPointerDiChuyen(tenTruc, suKien) {
  if (trangThaiDieuKhien.cacPointer.get(suKien.pointerId) !== tenTruc) {
    return;
  }
  suKien.preventDefault();
  if (tenTruc === "lai" && cacTruc[tenTruc].kieu === "vo_lang") {
    const gocMoi = layGocVoLangTuSuKien(suKien);
    if (gocMoi === null) {
      trangThaiDieuKhien.gocPointerVoLangTruoc = null;
      return;
    }
    if (trangThaiDieuKhien.gocPointerVoLangTruoc === null) {
      trangThaiDieuKhien.gocPointerVoLangTruoc = gocMoi;
      return;
    }
    const chenhLech = layChenhLechGocVoLang(
      gocMoi,
      trangThaiDieuKhien.gocPointerVoLangTruoc
    );
    trangThaiDieuKhien.gocVoLang = Math.max(
      -GOC_VO_LANG_TOI_DA,
      Math.min(GOC_VO_LANG_TOI_DA, trangThaiDieuKhien.gocVoLang + chenhLech)
    );
    trangThaiDieuKhien.gocPointerVoLangTruoc = gocMoi;
    phanTu.bieuTuongVoLang.style.transform = "rotate(" + trangThaiDieuKhien.gocVoLang + "deg)";
    datGiaTriTruc(
      "lai",
      Math.round(trangThaiDieuKhien.gocVoLang / GOC_VO_LANG_TOI_DA * 100),
      false
    );
    return;
  }
  datGiaTriTruc(tenTruc, layGiaTriTheoViTri(tenTruc, suKien), false);
}

function xuLyPointerKetThuc(tenTruc, suKien) {
  if (trangThaiDieuKhien.cacPointer.get(suKien.pointerId) !== tenTruc) {
    return;
  }
  trangThaiDieuKhien.cacPointer.delete(suKien.pointerId);
  cacTruc[tenTruc].phanTu.classList.remove("dang-keo");
  if (tenTruc === "lai") {
    trangThaiDieuKhien.gocVoLang = 0;
    trangThaiDieuKhien.gocPointerVoLangTruoc = null;
    datGiaTriTruc("lai", 0, true);
    capNhatGiaTriCanGat("lai");
    return;
  }
  datGiaTriTruc(tenTruc, 0, true);
}

function ganSuKienCanGat() {
  Object.keys(cacTruc).forEach(function (tenTruc) {
    const phanTuCan = cacTruc[tenTruc].phanTu;
    phanTuCan.addEventListener("pointerdown", function (suKien) {
      xuLyPointerXuong(tenTruc, suKien);
    });
    phanTuCan.addEventListener("pointermove", function (suKien) {
      xuLyPointerDiChuyen(tenTruc, suKien);
    });
    ["pointerup", "pointercancel", "lostpointercapture"].forEach(function (tenSuKien) {
      phanTuCan.addEventListener(tenSuKien, function (suKien) {
        xuLyPointerKetThuc(tenTruc, suKien);
      });
    });
  });
}

function datKieuLai(kieu) {
  if (kieu === cacTruc.lai.kieu) {
    return;
  }

  trangThaiDieuKhien.cacPointer.forEach(function (tenTruc, idPointer) {
    if (tenTruc !== "lai") {
      return;
    }
    trangThaiDieuKhien.cacPointer.delete(idPointer);
    phanTu.canLai.classList.remove("dang-keo");
    if (phanTu.canLai.hasPointerCapture(idPointer)) {
      phanTu.canLai.releasePointerCapture(idPointer);
    }
  });

  cacTruc.lai.kieu = kieu;
  const dangDungThanhNgang = kieu === "ngang";
  phanTu.canLai.classList.toggle("che-do-thanh-ngang", dangDungThanhNgang);
  phanTu.nutKieuVoLang.classList.toggle("dang-chon", !dangDungThanhNgang);
  phanTu.nutKieuVoLang.setAttribute("aria-pressed", String(!dangDungThanhNgang));
  phanTu.nutKieuThanhNgang.classList.toggle("dang-chon", dangDungThanhNgang);
  phanTu.nutKieuThanhNgang.setAttribute("aria-pressed", String(dangDungThanhNgang));
  phanTu.canLai.setAttribute(
    "aria-label",
    dangDungThanhNgang ? "Đánh lái bằng thanh ngang" : "Đánh lái bằng vô lăng"
  );
  phanTu.ghiChuLai.textContent = dangDungThanhNgang
    ? "Kéo thanh ngang để đánh lái (chỉ bẻ lái khi có ga). Thả tay để trả về giữa."
    : "Xoay vành vô lăng để đánh lái (chỉ bẻ lái khi có ga). Thả tay vô lăng tự trả thẳng.";

  try {
    window.localStorage.setItem("kieuLaiRobot", kieu);
  } catch (loiLuuKieuLai) {
    hienThiToast("Không thể lưu chế độ lái trên trình duyệt này.", "loi");
  }

  trangThaiDieuKhien.gocVoLang = 0;
  trangThaiDieuKhien.gocPointerVoLangTruoc = null;
  datGiaTriTruc("lai", 0, true);
  capNhatGiaTriCanGat("lai");
}

function datGiaTriTheoPhim(tenTruc, cacPhimAm, cacPhimDuong) {
  const coPhimAm = cacPhimAm.some(function (phim) {
    return trangThaiDieuKhien.cacPhimDangNhan.has(phim);
  });
  const coPhimDuong = cacPhimDuong.some(function (phim) {
    return trangThaiDieuKhien.cacPhimDangNhan.has(phim);
  });
  const giaTri = coPhimAm === coPhimDuong ? 0 : coPhimAm ? -100 : 100;
  if (!Array.from(trangThaiDieuKhien.cacPointer.values()).includes(tenTruc)) {
    datGiaTriTruc(tenTruc, giaTri, false);
  }
}

function capNhatDieuKhienBanPhim() {
  datGiaTriTheoPhim("ga", ["s", "arrowdown"], ["w", "arrowup"]);
  datGiaTriTheoPhim("lai", ["a", "arrowleft"], ["d", "arrowright"]);
  datGiaTriTheoPhim("xoay", ["z"], ["c"]);

  const dangNha = trangThaiDieuKhien.cacPhimDangNhan.has("q");
  const dangKep = trangThaiDieuKhien.cacPhimDangNhan.has("e");
  const tocDoGap = trangThaiDieuKhien.cacPhimDangNhan.has("shift") ? 100 : 40;
  const giaTriGap = dangNha === dangKep ? 0 : dangNha ? tocDoGap : -tocDoGap;
  if (!Array.from(trangThaiDieuKhien.cacPointer.values()).includes("vanTocGap")) {
    datGiaTriTruc("vanTocGap", giaTriGap, false);
  }
}

function layPhimDieuKhien(suKien) {
  const phimTheoMa = {
    KeyW: "w",
    KeyS: "s",
    KeyA: "a",
    KeyD: "d",
    KeyZ: "z",
    KeyC: "c",
    KeyQ: "q",
    KeyE: "e",
    ArrowUp: "arrowup",
    ArrowDown: "arrowdown",
    ArrowLeft: "arrowleft",
    ArrowRight: "arrowright",
    ShiftLeft: "shift",
    ShiftRight: "shift",
    Space: " ",
    Digit1: "1",
    Digit2: "2",
    Digit3: "3"
  };
  return phimTheoMa[suKien.code] || "";
}

function xuLyPhimXuong(suKien) {
  const coHopThoaiMo = !phanTu.lopDangNhap.classList.contains("an") ||
    !phanTu.lopCaiDat.classList.contains("an") ||
    !phanTu.lopNhatKy.classList.contains("an");
  if (coHopThoaiMo && suKien.code !== "Space") return;
  const phanTuDangNhap = suKien.target instanceof HTMLElement &&
    (suKien.target.matches("input, select, textarea") ||
      suKien.target.isContentEditable);
  if (phanTuDangNhap) {
    return;
  }

  const phim = layPhimDieuKhien(suKien);
  if (phim === "") {
    return;
  }
  const phimDieuKhien = [
    "w", "s", "a", "d", "z", "c", "q", "e",
    "arrowup", "arrowdown", "arrowleft", "arrowright",
    "shift", " "
  ];
  if (phimDieuKhien.includes(phim)) {
    suKien.preventDefault();
  }

  if (suKien.code === "Space" && !suKien.repeat) {
    if (!phanTu.nutEstop.disabled && !trangThaiDieuKhien.dungKhanCap) {
      dungTatCaCanGat(false, false);
      guiJson({ loai: "dung_khan_cap" });
      hienThiToast("Đã gửi yêu cầu dừng khẩn cấp.", "loi");
    }
    return;
  }

  if (["1", "2", "3"].includes(phim) && !suKien.repeat && coTheDieuKhien()) {
    datCapSo(Number(phim));
    return;
  }

  if (phimDieuKhien.includes(phim) && !suKien.repeat && coTheDieuKhien()) {
    trangThaiDieuKhien.cacPhimDangNhan.add(phim);
    capNhatDieuKhienBanPhim();
  }
}

function xuLyPhimLen(suKien) {
  const phim = layPhimDieuKhien(suKien);
  if (!trangThaiDieuKhien.cacPhimDangNhan.has(phim)) {
    return;
  }
  suKien.preventDefault();
  trangThaiDieuKhien.cacPhimDangNhan.delete(phim);
  capNhatDieuKhienBanPhim();
  guiDieuKhien(true);
}

function datCapSo(capSo) {
  if (!coTheDieuKhien() || ![1, 2, 3].includes(capSo)) {
    return;
  }
  trangThaiDieuKhien.capSo = capSo;
  document.querySelectorAll(".nut-cap-so").forEach(function (nut) {
    nut.classList.toggle("dang-chon", Number(nut.dataset.capSo) === capSo);
  });
  guiDieuKhien(true);
}

function xuLyNutEstop() {
  if (trangThaiDieuKhien.dungKhanCap) {
    if (!laAdmin()) {
      hienThiToast("Chỉ Admin mới được mở khóa dừng khẩn cấp.", "loi");
      return;
    }
    const maPinAdmin = trangThaiDieuKhien.maPinAdminDaNhap;
    if (typeof maPinAdmin !== "string" || maPinAdmin.trim() === "") {
      hienThiToast("Hãy đăng nhập lại Admin để mở khóa dừng khẩn cấp.", "loi");
      moHopDangNhap();
      return;
    }
    guiJson({ loai: "mo_khoa", maPin: maPinAdmin.trim() });
  } else if (laAdmin() || dangLaChuLai()) {
    dungTatCaCanGat(false, false);
    guiJson({ loai: "dung_khan_cap" });
    hienThiToast("Đã gửi yêu cầu dừng khẩn cấp.", "loi");
  }
}

function moCaiDatRam() {
  if (!laAdmin() || !laSocketMo()) {
    return;
  }
  phanTu.lopCaiDat.classList.remove("an");
}

function xuLyLuuCaiDat(suKien) {
  suKien.preventDefault();
  if (!laAdmin() || !laSocketMo()) {
    hienThiToast("Chỉ Admin đang kết nối mới được cài đặt RAM.", "loi");
    return;
  }

  const heSoCanBangTrai = Number(phanTu.heSoTrai.value);
  const heSoCanBangPhai = Number(phanTu.heSoPhai.value);
  const gocKepAnToan = Number(phanTu.gocKepAnToan.value);
  const gocMoAnToan = Number(phanTu.gocMoAnToan.value);
  const heSoHopLe = Number.isFinite(heSoCanBangTrai) &&
    Number.isFinite(heSoCanBangPhai) &&
    heSoCanBangTrai >= 0.5 && heSoCanBangTrai <= 1.5 &&
    heSoCanBangPhai >= 0.5 && heSoCanBangPhai <= 1.5;
  const gocHopLe = Number.isFinite(gocKepAnToan) &&
    Number.isFinite(gocMoAnToan) &&
    gocKepAnToan >= 0 &&
    gocKepAnToan < gocMoAnToan &&
    gocMoAnToan <= 90;

  if (!heSoHopLe || !gocHopLe) {
    hienThiToast("Hệ số phải từ 0,5 đến 1,5; góc phải thỏa 0 ≤ góc kẹp < góc mở ≤ 90.", "loi");
    return;
  }

  if (trangThaiDieuKhien.gocServoHienTai < gocKepAnToan ||
      trangThaiDieuKhien.gocServoHienTai > gocMoAnToan) {
    hienThiToast("Góc Servo hiện tại nằm ngoài khoảng mới; Firmware sẽ từ chối cấu hình.", "loi");
    return;
  }

  guiJson({
    loai: "cau_hinh_ram",
    heSoCanBangTrai: Number(heSoCanBangTrai.toFixed(2)),
    heSoCanBangPhai: Number(heSoCanBangPhai.toFixed(2)),
    gocKepAnToan: gocKepAnToan,
    gocMoAnToan: gocMoAnToan
  });
}

function xuLyNhanQuyen() {
  if (trangThaiDieuKhien.vaiTro !== "XEM_CHO_QUYEN" ||
      trangThaiDieuKhien.idNguoiDangDieuKhien !== null) {
    return;
  }
  guiJson({ loai: "nhan_quyen" });
}

function xuLyChiemQuyen() {
  if (!laAdmin() || dangLaChuLai()) {
    return;
  }
  guiJson({ loai: "chiem_quyen" });
}

function xuLyNhaQuyen() {
  if (!dangLaChuLai()) {
    return;
  }
  dungTatCaCanGat(false, false);
  guiJson({ loai: "thoat_dieu_khien" });
}

function xuLyMatTieuDiem() {
  dungTatCaCanGat(true, false);
}

async function guiYeuCauLog(duongDan, tuyChon) {
  const headers = Object.assign({}, tuyChon && tuyChon.headers ? tuyChon.headers : {}, {
    "X-Ma-Pin": trangThaiDieuKhien.maPinAdminDaNhap
  });
  const phanHoi = await fetch(duongDan, Object.assign({}, tuyChon || {}, { headers: headers }));
  if (!phanHoi.ok) {
    const thongDiep = await phanHoi.text();
    throw new Error("HTTP " + phanHoi.status + (thongDiep ? ": " + thongDiep : ""));
  }
  return phanHoi;
}

async function napThongTinNhatKy() {
  const phanHoi = await guiYeuCauLog("/api/log/thong-tin");
  const duLieu = await phanHoi.json();
  phanTu.thongTinNhatKy.textContent =
    "Thẻ " + (duLieu.loaiThe || "không rõ") + " · còn " +
    Number(duLieu.conTrongMb || 0) + " / " + Number(duLieu.tongMb || 0) +
    " MB · phiên " + (duLieu.phienHienTai || "—") + " · đã ghi " +
    Number(duLieu.soBanGhiDaGhi || 0) + " / bỏ qua " +
    Number(duLieu.soBanGhiBiBoQua || 0);
}

async function napDanhSachPhienLog() {
  const phanHoi = await guiYeuCauLog("/api/log/phien");
  const duLieu = await phanHoi.json();
  const phienHienTai = phanTu.chonPhienLog.value;
  phanTu.chonPhienLog.replaceChildren();
  (duLieu.danhSach || []).forEach(function (muc) {
    const luaChon = document.createElement("option");
    luaChon.value = muc.phien;
    luaChon.textContent = muc.phien;
    phanTu.chonPhienLog.appendChild(luaChon);
  });
  if (phanTu.chonPhienLog.options.length) {
    const vanCon = Array.from(phanTu.chonPhienLog.options)
      .some(function (luaChon) { return luaChon.value === phienHienTai; });
    phanTu.chonPhienLog.value = vanCon ? phienHienTai :
      (duLieu.danhSach[0] && duLieu.danhSach[0].phien) || "";
  }
  trangThaiDieuKhien.cacTepLog = duLieu.danhSach || [];
  napLuaChonTepLog();
}

function napLuaChonTepLog() {
  const tepTruoc = phanTu.chonTepLog.value;
  const phien = trangThaiDieuKhien.cacTepLog.find(function (muc) {
    return muc.phien === phanTu.chonPhienLog.value;
  });
  const tepHopLe = phien ? (phien.tep || []).filter(function (tep) {
    return tep.ten.indexOf(trangThaiDieuKhien.nhomLog + "_") === 0;
  }).sort(function (a, b) {
    const soA = Number((a.ten.match(/_(\d+)\.csv$/) || [])[1] || 0);
    const soB = Number((b.ten.match(/_(\d+)\.csv$/) || [])[1] || 0);
    return soB - soA;
  }) : [];
  phanTu.chonTepLog.replaceChildren();
  const moiNhat = document.createElement("option");
  moiNhat.value = "";
  moiNhat.textContent = "Tệp mới nhất";
  phanTu.chonTepLog.appendChild(moiNhat);
  tepHopLe.forEach(function (tep) {
    const luaChon = document.createElement("option");
    luaChon.value = tep.ten;
    luaChon.textContent = tep.ten + " (" + tep.kichThuocByte + " byte)";
    phanTu.chonTepLog.appendChild(luaChon);
  });
  phanTu.chonTepLog.disabled = tepHopLe.length === 0;
  const vanConTep = tepHopLe.some(function (tep) { return tep.ten === tepTruoc; });
  phanTu.chonTepLog.value = vanConTep ? tepTruoc : "";
}

function taoUrlXemLog() {
  const thamSo = new URLSearchParams({
    nhom: trangThaiDieuKhien.nhomLog,
    gioiHan: "30",
    conTro: String(trangThaiDieuKhien.conTroLog)
  });
  if (phanTu.chonPhienLog.value) thamSo.set("phien", phanTu.chonPhienLog.value);
  if (phanTu.chonTepLog.value) thamSo.set("tep", phanTu.chonTepLog.value);
  if (phanTu.locMucLog.value) thamSo.set("muc", phanTu.locMucLog.value);
  if (phanTu.locIpLog.value.trim()) thamSo.set("ip", phanTu.locIpLog.value.trim());
  if (phanTu.locTuKhoaLog.value.trim()) thamSo.set("tuKhoa", phanTu.locTuKhoaLog.value.trim());
  return "/api/log/xem?" + thamSo.toString();
}

function taoDongMoRongLog(cot, duLieu) {
  const hangChiTiet = document.createElement("tr");
  const o = document.createElement("td");
  o.colSpan = Math.max(cot.length, 1);
  const danhSach = document.createElement("dl");
  danhSach.className = "chi-tiet-snapshot";
  cot.forEach(function (tenCot, viTri) {
    const ten = document.createElement("dt");
    const giaTri = document.createElement("dd");
    ten.textContent = tenCot;
    giaTri.textContent = duLieu[viTri] || "";
    danhSach.append(ten, giaTri);
  });
  o.appendChild(danhSach);
  hangChiTiet.appendChild(o);
  return hangChiTiet;
}

function hienThiBangNhatKy(duLieu, lamMoi) {
  const cacCot = Array.isArray(duLieu.cot) && duLieu.cot.length > 0
    ? duLieu.cot
    : (HEADER_LOG_MAC_DINH[trangThaiDieuKhien.nhomLog] || []);
  if (lamMoi) {
    phanTu.dauBangLog.replaceChildren();
    phanTu.thanBangLog.replaceChildren();
    const hangTieuDe = document.createElement("tr");
    cacCot.forEach(function (tenCot) {
      const o = document.createElement("th");
      o.textContent = tenCot;
      hangTieuDe.appendChild(o);
    });
    phanTu.dauBangLog.appendChild(hangTieuDe);
  }
  const cacDong = Array.isArray(duLieu.danhSach) ? duLieu.danhSach : [];
  if (lamMoi && cacDong.length === 0) {
    const hangRong = document.createElement("tr");
    const oRong = document.createElement("td");
    oRong.colSpan = Math.max(cacCot.length, 1);
    oRong.textContent = "Chưa có bản ghi nào.";
    hangRong.appendChild(oRong);
    phanTu.thanBangLog.appendChild(hangRong);
  }
  cacDong.forEach(function (giaTriHang) {
    const hang = document.createElement("tr");
    giaTriHang.forEach(function (giaTri, viTri) {
      const o = document.createElement("td");
      o.textContent = giaTri;
      if (cacCot[viTri] === "muc") {
        o.className = "muc-" + String(giaTri).toLowerCase();
      }
      hang.appendChild(o);
    });
    if (trangThaiDieuKhien.nhomLog === "su_kien") {
      hang.addEventListener("click", function () {
        const hangSau = hang.nextElementSibling;
        if (hangSau && hangSau.classList.contains("hang-chi-tiet-log")) {
          hangSau.remove();
        } else {
          const moRong = taoDongMoRongLog(cacCot, giaTriHang);
          moRong.className = "hang-chi-tiet-log";
          hang.after(moRong);
        }
      });
    }
    phanTu.thanBangLog.appendChild(hang);
  });
  trangThaiDieuKhien.conTroTiepTheoLog = Number(duLieu.conTroTiepTheo || 0);
  phanTu.nutCuHonLog.disabled = trangThaiDieuKhien.conTroTiepTheoLog === 0;
}

async function taiDuLieuNhatKy(lamMoi) {
  const maYeuCau = ++trangThaiDieuKhien.maYeuCauLog;
  if (lamMoi) trangThaiDieuKhien.conTroLog = 0;
  phanTu.loiNhatKy.textContent = "";
  phanTu.nutCuHonLog.disabled = true;
  if (lamMoi) {
    phanTu.dauBangLog.replaceChildren();
    phanTu.thanBangLog.replaceChildren();
  }
  try {
    const phanHoi = await guiYeuCauLog(taoUrlXemLog());
    const duLieu = await phanHoi.json();
    if (maYeuCau !== trangThaiDieuKhien.maYeuCauLog) return;
    hienThiBangNhatKy(duLieu, lamMoi);
    trangThaiDieuKhien.conTroLog = trangThaiDieuKhien.conTroTiepTheoLog;
  } catch (loi) {
    if (maYeuCau !== trangThaiDieuKhien.maYeuCauLog) return;
    phanTu.loiNhatKy.textContent = "Không tải được nhật ký: " + loi.message;
  }
}

async function napDuLieuNhatKy(lamMoi) {
  trangThaiDieuKhien.dangTaiNhatKy = true;
  try {
    await taiDuLieuNhatKy(lamMoi);
  } finally {
    trangThaiDieuKhien.dangTaiNhatKy = false;
  }
}

async function moNhatKy() {
  if (!laAdmin() || !laSocketMo() || trangThaiDieuKhien.dangTaiNhatKy) return;
  phanTu.lopNhatKy.classList.remove("an");
  phanTu.loiNhatKy.textContent = "";
  trangThaiDieuKhien.dangTaiNhatKy = true;
  try {
    await napThongTinNhatKy();
    await napDanhSachPhienLog();
    await taiDuLieuNhatKy(true);
  } catch (loi) {
    phanTu.loiNhatKy.textContent = "Không đọc được thông tin thẻ SD: " + loi.message;
  } finally {
    trangThaiDieuKhien.dangTaiNhatKy = false;
  }
}

async function taiCsvNhatKy() {
  if (!laAdmin() || !phanTu.chonPhienLog.value) return;
  const phien = trangThaiDieuKhien.cacTepLog.find(function (muc) {
    return muc.phien === phanTu.chonPhienLog.value;
  });
  const tepMoiNhat = phien && (phien.tep || []).filter(function (tep) {
    return tep.ten.indexOf(trangThaiDieuKhien.nhomLog + "_") === 0;
  }).sort(function (a, b) {
    const soA = Number((a.ten.match(/_(\d+)\.csv$/) || [])[1] || 0);
    const soB = Number((b.ten.match(/_(\d+)\.csv$/) || [])[1] || 0);
    return soB - soA;
  })[0];
  const tenTep = phanTu.chonTepLog.value || (tepMoiNhat && tepMoiNhat.ten) || "";
  const thamSo = new URLSearchParams({
    phien: phanTu.chonPhienLog.value,
    tep: tenTep
  });
  if (!tenTep) {
    phanTu.loiNhatKy.textContent = "Chọn một tệp CSV trước khi tải xuống.";
    return;
  }
  try {
    const phanHoi = await guiYeuCauLog("/api/log/tai?" + thamSo.toString());
    const tep = await phanHoi.blob();
    const url = URL.createObjectURL(tep);
    const lienKet = document.createElement("a");
    lienKet.href = url;
    lienKet.download = phanTu.chonPhienLog.value + "_" + tenTep;
    document.body.appendChild(lienKet);
    lienKet.click();
    lienKet.remove();
    URL.revokeObjectURL(url);
  } catch (loi) {
    phanTu.loiNhatKy.textContent = "Không tải được CSV: " + loi.message;
  }
}

function dangToanManHinh() {
  return Boolean(document.fullscreenElement || document.webkitFullscreenElement);
}

function capNhatNutToanManHinh() {
  phanTu.nutToanManHinh.textContent = dangToanManHinh()
    ? "Thoát toàn màn hình"
    : "Toàn màn hình";
}

function xuLyToanManHinh() {
  if (dangToanManHinh()) {
    const thoatToanManHinh = document.exitFullscreen || document.webkitExitFullscreen;
    if (thoatToanManHinh) {
      Promise.resolve(thoatToanManHinh.call(document)).catch(function () {
        hienThiToast("Không thể thoát chế độ toàn màn hình.", "loi");
      });
    }
    return;
  }
  const yeuCauToanManHinh = document.documentElement.requestFullscreen ||
    document.documentElement.webkitRequestFullscreen;
  if (yeuCauToanManHinh) {
    Promise.resolve(yeuCauToanManHinh.call(document.documentElement)).catch(function () {
      hienThiToast("Trình duyệt này không hỗ trợ toàn màn hình; hãy thêm trang vào Màn hình chính.", "loi");
    });
  } else {
    hienThiToast("Trình duyệt này không hỗ trợ toàn màn hình; hãy thêm trang vào Màn hình chính.", "loi");
  }
}

function capNhatSauThayDoiToanManHinh() {
  capNhatNutToanManHinh();
  Object.keys(cacTruc).forEach(capNhatGiaTriCanGat);
}

function ganSuKienGiaoDien() {
  phanTu.chonVaiTro.addEventListener("change", capNhatTruongMaPin);
  phanTu.bieuMauDangNhap.addEventListener("submit", xuLyBamGuiDangNhap);
  phanTu.nutDoiQuyen.addEventListener("click", moHopDangNhap);
  phanTu.nutHuyDangNhap.addEventListener("click", function () {
    phanTu.lopDangNhap.classList.add("an");
  });
  phanTu.nutNhanQuyen.addEventListener("click", xuLyNhanQuyen);
  phanTu.nutChiemQuyen.addEventListener("click", xuLyChiemQuyen);
  phanTu.nutNhaQuyen.addEventListener("click", xuLyNhaQuyen);
  phanTu.nutToanManHinh.addEventListener("click", xuLyToanManHinh);
  phanTu.nutEstop.addEventListener("click", xuLyNutEstop);
  phanTu.nutCaiDat.addEventListener("click", moCaiDatRam);
  phanTu.nutNhatKy.addEventListener("click", moNhatKy);
  phanTu.nutDongNhatKy.addEventListener("click", function () {
    phanTu.lopNhatKy.classList.add("an");
  });
  document.querySelectorAll(".tab-nhat-ky").forEach(function (nut) {
    nut.addEventListener("click", function () {
      document.querySelectorAll(".tab-nhat-ky").forEach(function (tab) {
        tab.classList.toggle("dang-chon", tab === nut);
      });
      trangThaiDieuKhien.nhomLog =
        nut.dataset.nhom === "su_kien" || nut.dataset.nhom === "dieu_khien"
          ? nut.dataset.nhom : "su_kien";
      napLuaChonTepLog();
      napDuLieuNhatKy(true);
    });
  });
  phanTu.chonPhienLog.addEventListener("change", function () {
    napLuaChonTepLog();
    napDuLieuNhatKy(true);
  });
  phanTu.chonTepLog.addEventListener("change", function () { napDuLieuNhatKy(true); });
  phanTu.locMucLog.addEventListener("change", function () { napDuLieuNhatKy(true); });
  phanTu.locIpLog.addEventListener("change", function () { napDuLieuNhatKy(true); });
  phanTu.locTuKhoaLog.addEventListener("change", function () { napDuLieuNhatKy(true); });
  [phanTu.locIpLog, phanTu.locTuKhoaLog].forEach(function (oNhap) {
    oNhap.addEventListener("keydown", function (suKien) {
      if (suKien.key === "Enter") {
        suKien.preventDefault();
        napDuLieuNhatKy(true);
      }
    });
  });
  phanTu.nutTaiLaiLog.addEventListener("click", async function () {
    if (trangThaiDieuKhien.dangTaiNhatKy) return;
    trangThaiDieuKhien.dangTaiNhatKy = true;
    try {
      await napThongTinNhatKy();
      await napDanhSachPhienLog();
      await taiDuLieuNhatKy(true);
    } catch (loi) {
      phanTu.loiNhatKy.textContent = "Không thể tải lại: " + loi.message;
    } finally {
      trangThaiDieuKhien.dangTaiNhatKy = false;
    }
  });
  phanTu.nutCuHonLog.addEventListener("click", function () {
    if (trangThaiDieuKhien.conTroTiepTheoLog > 0) {
      trangThaiDieuKhien.conTroLog = trangThaiDieuKhien.conTroTiepTheoLog;
      napDuLieuNhatKy(false);
    }
  });
  phanTu.nutMoiNhatLog.addEventListener("click", function () { napDuLieuNhatKy(true); });
  phanTu.nutTaiCsvLog.addEventListener("click", taiCsvNhatKy);
  phanTu.bieuMauCaiDat.addEventListener("submit", xuLyLuuCaiDat);
  phanTu.nutDongCaiDat.addEventListener("click", function () {
    phanTu.lopCaiDat.classList.add("an");
  });
  document.querySelectorAll(".nut-cap-so").forEach(function (nut) {
    nut.addEventListener("click", function () {
      datCapSo(Number(nut.dataset.capSo));
    });
  });
  phanTu.nutKieuVoLang.addEventListener("click", function () {
    datKieuLai("vo_lang");
  });
  phanTu.nutKieuThanhNgang.addEventListener("click", function () {
    datKieuLai("ngang");
  });

  document.addEventListener("keydown", xuLyPhimXuong);
  document.addEventListener("keyup", xuLyPhimLen);
  window.addEventListener("blur", xuLyMatTieuDiem);
  document.addEventListener("visibilitychange", function () {
    if (document.visibilityState !== "visible") {
      xuLyMatTieuDiem();
    }
  });
  document.addEventListener("contextmenu", function (suKien) {
    suKien.preventDefault();
    xuLyMatTieuDiem();
  });
  window.addEventListener("resize", function () {
    Object.keys(cacTruc).forEach(capNhatGiaTriCanGat);
  });
  document.addEventListener("fullscreenchange", capNhatSauThayDoiToanManHinh);
  document.addEventListener("webkitfullscreenchange", capNhatSauThayDoiToanManHinh);
}

function khoiTaoGiaoDien() {
  ganSuKienCanGat();
  ganSuKienGiaoDien();
  try {
    if (window.localStorage.getItem("kieuLaiRobot") === "ngang") {
      datKieuLai("ngang");
    }
  } catch (loiDocKieuLai) {
    hienThiToast("Không thể đọc chế độ lái đã lưu trên trình duyệt này.", "loi");
  }
  capNhatNutToanManHinh();
  capNhatTruongMaPin();
  Object.keys(cacTruc).forEach(capNhatGiaTriCanGat);
  capNhatTrangThaiRobot();
  capNhatHud();
  window.setInterval(function () {
    const thoiGianHienTai = performance.now();
    if (trangThaiDieuKhien.daChonVaiTro &&
        thoiGianHienTai - trangThaiDieuKhien.lanGuiNhipCuoi >= 300) {
      guiNhipTim();
    }
  }, 50);
}

khoiTaoGiaoDien();
