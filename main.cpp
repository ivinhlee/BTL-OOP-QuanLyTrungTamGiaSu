// ============================================================================
//  HỆ THỐNG KẾT NỐI GIA SƯ  --  1 file .cpp (C++17), thư viện chuẩn.  (v2)
//  Biên dịch:  g++ -std=c++17 -Wall -Wextra -o hethong main.cpp
//  Nguyên tắc vibe-coding: mỗi khối có comment [OOP #n] để map vào báo cáo.
// ============================================================================
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iomanip>
#include <map>
#include <cctype>
#include <ctime>
#include <limits>
#include <stdexcept>

using namespace std;

// ---- Màu ANSI (điểm cộng: BXH tô màu) ----
namespace Mau {
    const string RESET="\033[0m", DO="\033[1;31m", XANHLA="\033[1;32m",
                 VANG="\033[1;33m", XANHDUONG="\033[1;34m", TIM="\033[1;35m", CYAN="\033[1;36m",
                 CHON="\033[1;97m",   // trắng sáng đậm: prompt nhập số / chọn
                 CAM="\033[1;91m",    // đỏ cam: số thứ tự trong danh sách
                 MENU="\033[0;36m",   // cyan thường: thân menu chức năng
                 XAM="\033[0;37m";    // xám nhạt: nội dung phụ
}

// ============================ ENUM & TIỆN ÍCH ===============================
enum class VaiTro { ADMIN, PHU_HUYNH, GIA_SU };
enum class TrangThaiDuyet { CHO_DUYET=0, DA_DUYET=1, TU_CHOI=2 };

// Gia sư nhận lớp theo môn dạy; học phí do phụ huynh đề xuất và chỉ dùng để hiển thị/tính phí kết nối.

string vaiTroStr(VaiTro v){ switch(v){case VaiTro::ADMIN:return "ADMIN";case VaiTro::PHU_HUYNH:return "PHU_HUYNH";default:return "GIA_SU";} }
string ttDuyetStr(TrangThaiDuyet t){ switch(t){case TrangThaiDuyet::CHO_DUYET:return "CHO_DUYET";case TrangThaiDuyet::DA_DUYET:return "DA_DUYET";default:return "TU_CHOI";} }
// dd/mm/yyyy -> so ngay tuyet đoi (tự tính số ngày đã dạy theo ngày thật của máy)
long ngaySangSo(const string& d){
    if(d.size()<10) return 0;
    tm t{}; t.tm_mday=stoi(d.substr(0,2)); t.tm_mon=stoi(d.substr(3,2))-1; t.tm_year=stoi(d.substr(6,4))-1900;
    return (long)(mktime(&t)/86400);
}

bool sdtHopLe(const string& s){                       // TC_07
    if(s.size()<10 || s.size()>11) return false;
    for(char c: s) if(!isdigit((unsigned char)c)) return false;
    return true;
}
string tien(double x){ ostringstream os; os<<fixed<<setprecision(0)<<x; return os.str(); }
string ngayKey(const string& d){                      // dd/mm/yyyy -> yyyymmdd để so sánh
    if(d.size()<10) return d;
    return d.substr(6,4)+d.substr(3,2)+d.substr(0,2);
}
// Ngày thật của hệ thống; truNgay>0 => lùi lại vài ngày (cho dữ liệu mẫu)
string ngayHomNay(int truNgay=0){
    time_t now=time(nullptr) - (time_t)truNgay*86400;
    tm* l=localtime(&now);
    char buf[16]; strftime(buf,sizeof(buf),"%d/%m/%Y",l);
    return string(buf);
}
vector<string> tach(const string& line, char phanCach='|'){
    vector<string> kq; string tmp; stringstream ss(line);
    while(getline(ss,tmp,phanCach)) kq.push_back(tmp);
    return kq;
}
string nhapDong(const string& prompt){ cout<<prompt; string s; if(!getline(cin,s)){ cin.clear(); return ""; } if(!s.empty() && s.back()=='\r') s.pop_back(); return s; }
int nhapSo(const string& prompt){
    while(true){ cout<<Mau::CHON<<prompt<<Mau::RESET; string s; if(!getline(cin,s)){ cin.clear(); return 0; } if(!s.empty() && s.back()=='\r') s.pop_back();
        try{ size_t pos; int v=stoi(s,&pos); if(pos==s.size()) return v; }catch(...){}
        cout<<Mau::DO<<"  (!) Vui long nhap mot so nguyen.\n"<<Mau::RESET; }
}
double nhapDouble(const string& prompt){
    while(true){ cout<<prompt; string s; if(!getline(cin,s)){ cin.clear(); return 0; } if(!s.empty() && s.back()=='\r') s.pop_back();
        try{ size_t pos; double v=stod(s,&pos); if(pos==s.size()) return v; }catch(...){}
        cout<<Mau::DO<<"  (!) Vui long nhap mot so thuc.\n"<<Mau::RESET; }
}

// ---- Menu 8 môn học cố định (tránh lỗi dấu "Toán" vs "Toan") ----
const string MON_HOC[8] = {"Toan","Ly","Hoa","Sinh","Su","Dia","Anh","Van"};
string chonMon(const string& prompt, bool choPhepTatCa=false){
    while(true){
        cout<<prompt<<"\n";
        int i=1;
        if(choPhepTatCa) cout<<"  0. (Tất cả các môn)\n";
        for(auto& m: MON_HOC) cout<<"  "<<Mau::CAM<<i++<<". "<<Mau::RESET<<m<<"\n";
        int c=nhapSo("  Chọn: ");
        if(choPhepTatCa && c==0) return "";
        if(c>=1 && c<=8) return MON_HOC[c-1];
        cout<<Mau::DO<<"  Lựa chọn không hợp lệ, vui lòng chọn lại!\n"<<Mau::RESET;
    }
}

// ============================================================================
// [OOP #4 - DA HINH / INTERFACE]  Lop truu tuong InDuoc
//   - printInfo() thuần ảo: moi lop "in được" phải cai đat.
//   - Lam cha cua NguoiDung va cua YeuCau/HopDong/DanhGia -> chuỗi kế thừa 2 bậc.
// ============================================================================
class InDuoc {
public:
    virtual ~InDuoc() = default;
    virtual void printInfo(ostream& os) const = 0;    // THUẦN ẢO
};

// ============================================================================
// [OOP #5 - XU LY NGOAI LE]  Hệ phân cấp ngoại lệ (cây kế thừa thứ 2)
// ============================================================================
class LoiHeThong : public exception {
protected:
    string thongBao;
public:
    explicit LoiHeThong(string msg) : thongBao(move(msg)) {}
    const char* what() const noexcept override { return thongBao.c_str(); }
    virtual ~LoiHeThong() = default;
};
class DangNhapThatBaiException     : public LoiHeThong { public: using LoiHeThong::LoiHeThong; };
class TaiKhoanBiKhoaException      : public LoiHeThong { public: using LoiHeThong::LoiHeThong; };
class TrungLapDuLieuException      : public LoiHeThong { public: using LoiHeThong::LoiHeThong; };
class DuLieuKhongHopLeException    : public LoiHeThong { public: using LoiHeThong::LoiHeThong; };
class DoiTuongKhongTonTaiException : public LoiHeThong { public: using LoiHeThong::LoiHeThong; };
class ThaoTacKhongHopLeException   : public LoiHeThong { public: using LoiHeThong::LoiHeThong; };
class TrangThaiKhongHopLeException : public LoiHeThong { public: using LoiHeThong::LoiHeThong; };
class DuLieuRongException          : public LoiHeThong { public: using LoiHeThong::LoiHeThong; };

// ============================================================================
// LOP DanhGia : InDuoc   (FR05)
// ============================================================================
class DanhGia : public InDuoc {
private:
    string maHopDong, maGiaSu, nhanXet, ngay;
    int diem = 0;
public:
    DanhGia(string maHD, string maGS, int d, string nx, string ng)
        : maHopDong(move(maHD)), maGiaSu(move(maGS)), nhanXet(move(nx)), ngay(move(ng)) { setDiem(d); }
    void setDiem(int d){                             // TC_16: điểm ngoài 1..5 -> ném
        if(d<1 || d>5) throw DuLieuKhongHopLeException("Thang điểm đánh giá chỉ chấp nhận từ 1 đến 5!");
        diem = d;
    }
    int getDiem() const { return diem; }
    const string& getMaGiaSu() const { return maGiaSu; }
    const string& getMaHopDong() const { return maHopDong; }
    const string& getNhanXet() const { return nhanXet; }
    const string& getNgay() const { return ngay; }
    void printInfo(ostream& os) const override {
        os<<"  [DanhGia] HD="<<maHopDong<<" | GS="<<maGiaSu<<" | "<<diem<<"* | \""<<nhanXet<<"\" | "<<ngay;
    }
};

// ============================================================================
// LOP HoSoGiaSu  (FR06) - composition bên trong GiaSu (đã bỏ khuVuc)
// ============================================================================
class HoSoGiaSu {
private:
    string maHoSo, monDay, trinhDo;
    TrangThaiDuyet trangThai = TrangThaiDuyet::CHO_DUYET;
public:
    HoSoGiaSu() = default;
    HoSoGiaSu(string ma, string mon, string td)
        : maHoSo(move(ma)), monDay(move(mon)), trinhDo(move(td)) {}
    HoSoGiaSu(string ma, string mon, string td, double)
        : HoSoGiaSu(move(ma), move(mon), move(td)) {} // tương thích dữ liệu/code cũ, bỏ học phí mong muốn
    const string& getMaHoSo() const { return maHoSo; }
    const string& getMonDay() const { return monDay; }
    const string& getTrinhDo() const { return trinhDo; }
    TrangThaiDuyet getTrangThai() const { return trangThai; }
    void setTrangThai(TrangThaiDuyet t){ trangThai = t; }
    friend ostream& operator<<(ostream& os, const HoSoGiaSu& h){   // operator<< (điểm cộng)
        os<<"HoSo "<<h.maHoSo<<" | "<<h.monDay<<" | "<<h.trinhDo<<" | "<<ttDuyetStr(h.trangThai);
        return os;
    }
};

// ---- Khai báo trước để dùng con trỏ chéo ----
class YeuCauTimGiaSu;
class DangKyNhanLop;
class HopDong;
class ThanhToan;
class QuanLyHeThong;

// ============================================================================
// LOP YeuCauTimGiaSu : InDuoc   (FR03) - "nhận" nhiều ĐăngKý (đã bỏ khuVuc)
// ============================================================================
class YeuCauTimGiaSu : public InDuoc {
private:
    string maYeuCau, maPhuHuynh, monLoc, capHoc;
    double hocPhiDeXuat = 0;
    vector<DangKyNhanLop*> dsDangKy;
public:
    YeuCauTimGiaSu() = default;
    YeuCauTimGiaSu(string ma, string maPH, string mon, string cap, double hp)
        : maYeuCau(move(ma)), maPhuHuynh(move(maPH)), monLoc(move(mon)),
          capHoc(move(cap)) { setHocPhiDeXuat(hp); }
    void setHocPhiDeXuat(double hp){        // TC_12: học phí đề xuất <= 0 -> ném
        if(hp<=0) throw DuLieuKhongHopLeException("Học phí đề xuất phải lớn hơn 0!");
        hocPhiDeXuat = hp;
    }
    void themDangKy(DangKyNhanLop* dk){ dsDangKy.push_back(dk); }
    const string& getMaYeuCau() const { return maYeuCau; }
    const string& getMaPhuHuynh() const { return maPhuHuynh; }
    const string& getMonLoc() const { return monLoc; }
    const string& getCapHoc() const { return capHoc; }
    double getHocPhiDeXuat() const { return hocPhiDeXuat; }
    const vector<DangKyNhanLop*>& getDsDangKy() const { return dsDangKy; }
    void printInfo(ostream& os) const override {
        os<<"  [YeuCau] "<<maYeuCau<<" | "<<monLoc<<" "<<capHoc<<" | HP "<<tien(hocPhiDeXuat)
          <<" | "<<dsDangKy.size()<<" ung vien";
    }
};

// ============================================================================
// LOP DangKyNhanLop - association class (nhiều-nhiều GiaSu <-> YeuCau)  (FR07)
// ============================================================================
class DangKyNhanLop {
private:
    string maDangKy, maGiaSu, maYeuCau, ngayDangKy;
    TrangThaiDuyet trangThai = TrangThaiDuyet::CHO_DUYET;
public:
    DangKyNhanLop(string ma, string maGS, string maYC, string ng)
        : maDangKy(move(ma)), maGiaSu(move(maGS)), maYeuCau(move(maYC)), ngayDangKy(move(ng)) {}
    const string& getMaDangKy() const { return maDangKy; }
    const string& getMaGiaSu() const { return maGiaSu; }
    const string& getMaYeuCau() const { return maYeuCau; }
    const string& getNgayDangKy() const { return ngayDangKy; }
    TrangThaiDuyet getTrangThai() const { return trangThai; }
    void setTrangThai(TrangThaiDuyet t){ trangThai = t; }
};

// ============================================================================
// LOP HopDong : InDuoc   (FR10) - mô hình "sàn kết nối": phí 3x, trả 1 lần
// ============================================================================
class HopDong : public InDuoc {
private:
    string maHopDong, maYeuCau, maGiaSu, maPhuHuynh, ngayTao, ngayHoanThanh;
    double phiDichVu = 0;
public:
    HopDong(string ma, string maYC, string maGS, string maPH, string ngayTao, double phi)
        : maHopDong(move(ma)), maYeuCau(move(maYC)), maGiaSu(move(maGS)),
          maPhuHuynh(move(maPH)), ngayTao(move(ngayTao)), phiDichVu(phi) {}
    static double tinhPhiDichVu(double hocPhiDeXuat){ return 3.0 * hocPhiDeXuat; } // TC_14
    const string& getMaHopDong() const { return maHopDong; }
    const string& getMaYeuCau() const { return maYeuCau; }
    const string& getMaGiaSu() const { return maGiaSu; }
    const string& getMaPhuHuynh() const { return maPhuHuynh; }
    const string& getNgayTao() const { return ngayTao; }
    const string& getNgayHoanThanh() const { return ngayHoanThanh; }
    double getPhiDichVu() const { return phiDichVu; }
    void setNgayHoanThanh(const string& ng){ ngayHoanThanh = ng; }
    long soNgayDaDay() const { return ngaySangSo(ngayHomNay()) - ngaySangSo(ngayTao); } // tự động theo ngày thật
    bool duDieuKienDanhGia() const { return soNgayDaDay() >= 30; }                      // đủ 1 tháng -> được đánh giá
    void printInfo(ostream& os) const override {
        os<<"  [HopDong] "<<maHopDong<<" | YC="<<maYeuCau<<" | GS="<<maGiaSu<<" | PhiDV "<<tien(phiDichVu)
          <<" | "<<(duDieuKienDanhGia()? "Da du 1 thang (duoc danh gia)" : ("Dang day ("+to_string(soNgayDaDay())+" ngay)"))
          <<" | Tao "<<ngayTao<<(ngayHoanThanh.empty()?"":" | HT "+ngayHoanThanh);
    }
};

// ============================================================================
// LOP ThanhToan  (FR11) - hệ thống TỰ SINH khi chốt HĐ, soTien = phiDichVu
// ============================================================================
class ThanhToan {
private:
    string maThanhToan, maHopDong, ngay, hinhThuc;
    double soTien = 0;
public:
    ThanhToan(string ma, string maHD, string ng, double st, string ht)
        : maThanhToan(move(ma)), maHopDong(move(maHD)), ngay(move(ng)),
          hinhThuc(move(ht)), soTien(st) {}
    const string& getMaThanhToan() const { return maThanhToan; }
    const string& getMaHopDong() const { return maHopDong; }
    const string& getNgay() const { return ngay; }
    double getSoTien() const { return soTien; }
    const string& getHinhThuc() const { return hinhThuc; }
    void printInfo(ostream& os) const {
        os<<"  [ThanhToan] "<<maThanhToan<<" | HD="<<maHopDong<<" | "<<tien(soTien)<<"d | "<<hinhThuc<<" | "<<ngay;
    }
};

// ============================================================================
// [OOP #2 - KẾ THỪA + ĐA HÌNH]  NguoiDung : InDuoc  (lớp cha TRỪU TƯỢNG)
// ============================================================================
class NguoiDung : public InDuoc {
protected:
    string maNguoiDung, hoTen, soDienThoai, tenDangNhap, matKhau;
    bool biKhoa = false;
    QuanLyHeThong* heThong = nullptr;       // back-ref tới hệ thống điều phối
public:
    NguoiDung() = default;
    NguoiDung(string ma, string ten, string sdt, string tenDN, string mk)
        : maNguoiDung(move(ma)), hoTen(move(ten)), soDienThoai(move(sdt)),
          tenDangNhap(move(tenDN)), matKhau(move(mk)) {}
    virtual ~NguoiDung() = default;          // virtual destructor (chống leak)

    // --- [OOP #3 - ĐÓNG GÓI] getter/setter, setter validate + throw ---
    virtual VaiTro vaiTro() const = 0;      // THUẦN ẢO
    virtual void hienThiMenu() = 0;          // THUẦN ẢO (đa hình)

    void setHeThong(QuanLyHeThong* h){ heThong = h; }
    const string& getMaNguoiDung() const { return maNguoiDung; }
    const string& getHoTen() const { return hoTen; }
    const string& getTenDangNhap() const { return tenDangNhap; }
    const string& getSoDienThoai() const { return soDienThoai; }
    const string& getMatKhau() const { return matKhau; }
    void setMatKhau(const string& mk){ matKhau = mk; }
    bool getBiKhoa() const { return biKhoa; }
    void setBiKhoa(bool k){ biKhoa = k; }
    void setSoDienThoai(const string& sdt){        // TC_07
        if(!sdtHopLe(sdt)) throw DuLieuKhongHopLeException("Số điện thoại phải là chuỗi chữ số hợp lệ (10-11 số)!");
        soDienThoai = sdt;
    }
    bool dangNhap(const string& tenDN, const string& mk) const {  // FR01
        return tenDangNhap==tenDN && matKhau==mk;
    }
    void doiMatKhau(const string& cu, const string& moi){         // FR02
        if(matKhau!=cu) throw DangNhapThatBaiException("Mật khẩu hiện tại không đúng!");            // TC_03
        if(moi==cu)     throw DuLieuKhongHopLeException("Mật khẩu mới không được trùng với mật khẩu hiện tại!"); // TC_05
        if(moi.empty()) throw DuLieuKhongHopLeException("Mật khẩu mới không được để trống!");
        matKhau = moi;
    }
    void printInfo(ostream& os) const override {
        os<<"  ["<<vaiTroStr(vaiTro())<<"] "<<maNguoiDung<<" | "<<hoTen<<" | "<<soDienThoai
          <<" | "<<tenDangNhap<<(biKhoa?" | [BI KHOA]":"");
    }
};

// ------------------------------- GIA SƯ ------------------------------------
class GiaSu : public NguoiDung {
private:
    HoSoGiaSu hoSo;                                   // composition (SRP)
    double diemTB = 0;                                // tài sản uy tín
    int soLuotDanhGia = 0;
    vector<DanhGia> dsDanhGia;
public:
    GiaSu() = default;
    GiaSu(string ma, string ten, string sdt, string tenDN, string mk)
        : NguoiDung(move(ma), move(ten), move(sdt), move(tenDN), move(mk)) {}
    VaiTro vaiTro() const override { return VaiTro::GIA_SU; }

    HoSoGiaSu& getHoSo(){ return hoSo; }
    const HoSoGiaSu& getHoSo() const { return hoSo; }
    double getDiemTB() const { return diemTB; }
    int getSoLuotDanhGia() const { return soLuotDanhGia; }
    const vector<DanhGia>& getDsDanhGia() const { return dsDanhGia; }
    void napDanhGia(const DanhGia& dg){ dsDanhGia.push_back(dg); capNhatDiemTrungBinh(); }

    void taoHoSo(const string& mon, const string& td){  // FR06 (bỏ khuVuc, bỏ học phí mong muốn)
        hoSo = HoSoGiaSu("HS_"+maNguoiDung, mon, td);
    }
    void taoHoSo(const string& mon, const string& td, double){  // tương thích code/file cũ
        taoHoSo(mon, td);
    }
    void dangKyNhanLop(const string& maYC);            // FR07 (định nghĩa sau)

    void themDanhGia(const DanhGia& dg){ dsDanhGia.push_back(dg); capNhatDiemTrungBinh(); }
    void capNhatDiemTrungBinh(){                       // std::accumulate ý tưởng
        if(dsDanhGia.empty()){ diemTB=0; soLuotDanhGia=0; return; }
        long tong=0; for(const auto& d: dsDanhGia) tong += d.getDiem();
        soLuotDanhGia=(int)dsDanhGia.size(); diemTB=(double)tong/soLuotDanhGia;
    }
    bool operator<(const GiaSu& other) const {         // sort BXH (điểm cộng)
        if(diemTB!=other.diemTB) return diemTB>other.diemTB;
        if(soLuotDanhGia!=other.soLuotDanhGia) return soLuotDanhGia>other.soLuotDanhGia;
        return hoTen<other.hoTen;
    }
    friend ostream& operator<<(ostream& os, const GiaSu& gs);
    void hienThiMenu() override;
};
ostream& operator<<(ostream& os, const GiaSu& gs){
    os<<gs.hoTen<<" ("<<gs.tenDangNhap<<") | "<<gs.hoSo.getMonDay()<<" | "
      <<fixed<<setprecision(1)<<gs.diemTB<<"* ("<<gs.soLuotDanhGia<<" luot)";
    return os;
}

// ------------------------------ PHỤ HUYNH ----------------------------------
class PhuHuynh : public NguoiDung {
private:
    string diaChi;
public:
    PhuHuynh() = default;
    PhuHuynh(string ma, string ten, string sdt, string tenDN, string mk, string dc)
        : NguoiDung(move(ma), move(ten), move(sdt), move(tenDN), move(mk)), diaChi(move(dc)) {}
    VaiTro vaiTro() const override { return VaiTro::PHU_HUYNH; }
    const string& getDiaChi() const { return diaChi; }

    void timKiemGiaSu(const string& mon);                                  // tìm theo môn (""=tất cả)
    void taoYeuCau(const string& mon, const string& cap, double hp);       // FR03 (bỏ khuVuc)
    void chapNhanUngVien(const string& maYC, const string& maGS);          // FR10
    void danhGia(const string& maHD, int diem, const string& nx);          // FR05
    void hienThiMenu() override;
};

// -------------------------------- ADMIN ------------------------------------
class Admin : public NguoiDung {
public:
    Admin() = default;
    Admin(string ma, string ten, string sdt, string tenDN, string mk)
        : NguoiDung(move(ma), move(ten), move(sdt), move(tenDN), move(mk)) {}
    VaiTro vaiTro() const override { return VaiTro::ADMIN; }

    void quanLyTaiKhoan();                                   // FR08 (xem / khóa-mở khóa)
    void duyetHoSo(GiaSu& gs, bool dongY);                   // FR09
    void hienThiMenu() override;
};

// ============================================================================
// LOP BaoCaoThongKe  (FR12)
// ============================================================================
class BaoCaoThongKe {
private:
    string tuNgay, denNgay;
    int soHopDong = 0;
    double tongDoanhThu = 0;
public:
    BaoCaoThongKe(string tu, string den) : tuNgay(move(tu)), denNgay(move(den)) {
        if(ngayKey(tuNgay) > ngayKey(denNgay))   // TC_17: tuNgay > denNgay -> ném
            throw DuLieuKhongHopLeException("Ngày bắt đầu không được lớn hơn ngày kết thúc!");
    }
    void lapBaoCao(const vector<unique_ptr<HopDong>>& dsHD,
                   const vector<unique_ptr<ThanhToan>>& dsTT);   // TC_18: rỗng -> ném
    void xuatFile(const string& file) const;
    int getSoHopDong() const { return soHopDong; }
    double getTongDoanhThu() const { return tongDoanhThu; }
};

// ============================================================================
// LOP QuanLyHeThong (Manager/Controller) - std::unique_ptr quản lý bộ nhớ.
// ============================================================================
class QuanLyHeThong {
private:
    vector<unique_ptr<NguoiDung>>     dsNguoiDung;
    vector<unique_ptr<YeuCauTimGiaSu>> dsYeuCau;
    vector<unique_ptr<HopDong>>       dsHopDong;
    vector<unique_ptr<ThanhToan>>     dsThanhToan;
    vector<unique_ptr<DanhGia>>       dsDanhGia;
    vector<unique_ptr<DangKyNhanLop>> dsDangKy;
    NguoiDung* nguoiDangNhap = nullptr;
    int demND=0, demYC=0, demHD=0, demTT=0, demDK=0;
    string fileDuLieu = "dulieu_v3.txt";

    static string pad(int n, int w=3){ ostringstream os; os<<setw(w)<<setfill('0')<<n; return os.str(); }
    NguoiDung* timTheoTenDN(const string& tenDN){
        for(auto& nd: dsNguoiDung) if(nd->getTenDangNhap()==tenDN) return nd.get();
        return nullptr;
    }
public:
    // ---- tìm kiếm ----
    YeuCauTimGiaSu* getYeuCau(const string& ma){ for(auto& yc: dsYeuCau) if(yc->getMaYeuCau()==ma) return yc.get(); return nullptr; }
    HopDong* getHopDong(const string& ma){ for(auto& hd: dsHopDong) if(hd->getMaHopDong()==ma) return hd.get(); return nullptr; }
    GiaSu* getGiaSu(const string& ma){ for(auto& nd: dsNguoiDung) if(nd->vaiTro()==VaiTro::GIA_SU && nd->getMaNguoiDung()==ma) return static_cast<GiaSu*>(nd.get()); return nullptr; }
    const vector<unique_ptr<NguoiDung>>& getDsNguoiDung() const { return dsNguoiDung; }
    const vector<unique_ptr<YeuCauTimGiaSu>>& getDsYeuCau() const { return dsYeuCau; }
    const vector<unique_ptr<HopDong>>& getDsHopDong() const { return dsHopDong; }
    const vector<unique_ptr<ThanhToan>>& getDsThanhToan() const { return dsThanhToan; }
    vector<DangKyNhanLop*> dangKyCuaYeuCau(const string& maYC){
        vector<DangKyNhanLop*> r; for(auto& dk: dsDangKy) if(dk->getMaYeuCau()==maYC) r.push_back(dk.get()); return r;
    }
    bool daCoHopDong(const string& maYC){ for(auto& hd: dsHopDong) if(hd->getMaYeuCau()==maYC) return true; return false; } // yêu cầu đã chốt?
    void xemLopHocHienTai(const string& maTaiKhoan, VaiTro vaiTro);
    // ---- thêm đối tượng ----
    void themNguoiDung(unique_ptr<NguoiDung> nd){ nd->setHeThong(this); dsNguoiDung.push_back(move(nd)); }
    void themYeuCau(unique_ptr<YeuCauTimGiaSu> yc){ dsYeuCau.push_back(move(yc)); }
    void themDangKy(unique_ptr<DangKyNhanLop> dk){ dsDangKy.push_back(move(dk)); }
    void themHopDong(unique_ptr<HopDong> hd){ dsHopDong.push_back(move(hd)); }
    void themThanhToan(unique_ptr<ThanhToan> tt){ dsThanhToan.push_back(move(tt)); }
    void themDanhGiaHeThong(unique_ptr<DanhGia> dg){ dsDanhGia.push_back(move(dg)); }
    // ---- sinh mã ----
    string maND(){ return "ND"+pad(++demND); }
    string maYeuCauMoi(){ return "YC"+pad(++demYC); }
    string maHopDongMoi(){ return "HD"+pad(++demHD); }
    string maThanhToanMoi(){ return "TT"+pad(++demTT); }
    string maDangKyMoi(){ return "DK"+pad(++demDK); }
    bool tenDangNhapTonTai(const string& tenDN){ return timTheoTenDN(tenDN)!=nullptr; }

    // ---- nghiệp vụ lõi ----
    NguoiDung* dangNhap(const string& tenDN, const string& mk);   // FR01
    void seedOnFirstRun();
    void docFile();
    void ghiFile() const;
    void dangKyTaiKhoanMoi();                              // tự đăng ký Phụ huynh/Gia sư

    // ---- chọn từ danh sách (thay cho nhập mã) ----
    int  chonChiSo(int n);
    NguoiDung* chonNguoiDung();
    GiaSu* chonGiaSu();                                           // kèm trình độ + trạng thái hồ sơ
    HopDong* chonHopDongCuaPhuHuynh(const string& maPH);          // HĐ đã đủ 1 tháng
    YeuCauTimGiaSu* chonYeuCauCuaPhuHuynh(const string& maPH);
    YeuCauTimGiaSu* chonYeuCauMo(GiaSu* gs);                      // chỉ yêu cầu đang mở cùng môn dạy
    GiaSu* chonUngVien(const string& maYC);
    bool khop(const GiaSu* gs, const YeuCauTimGiaSu* yc);         // match: cùng môn

    // ---- menu (đa hình dispatch) ----
    void chay();
    void menuAdmin(Admin& ad);
    void menuPhuHuynh(PhuHuynh& ph);
    void menuGiaSu(GiaSu& gs);
    void xemBXH();
};

// ============================================================================
//  ĐỊNH NGHĨA PHƯƠNG THỨC
// ============================================================================
NguoiDung* QuanLyHeThong::dangNhap(const string& tenDN, const string& mk){
    NguoiDung* nd = timTheoTenDN(tenDN);
    if(!nd || !nd->dangNhap(tenDN, mk))
        throw DangNhapThatBaiException("Tên đăng nhập hoặc mật khẩu không chính xác!");   // TC_01
    if(nd->getBiKhoa())
        throw TaiKhoanBiKhoaException("Tài khoản của bạn đã bị khóa, vui lòng liên hệ Admin!"); // TC_02
    nguoiDangNhap = nd;
    return nd;
}

void BaoCaoThongKe::lapBaoCao(const vector<unique_ptr<HopDong>>& dsHD,
                              const vector<unique_ptr<ThanhToan>>& dsTT){
    string tu=ngayKey(tuNgay), den=ngayKey(denNgay);
    double tong=0.0; int dem=0;
    for(const auto& hd: dsHD){ string k=ngayKey(hd->getNgayTao()); if(k>=tu && k<=den) dem++; }
    for(const auto& tt: dsTT){ string k=ngayKey(tt->getNgay()); if(k>=tu && k<=den) tong += tt->getSoTien(); }
    if(dem==0 && tong==0.0)
        throw DuLieuRongException("Không tìm thấy dữ liệu phát sinh trong khoảng thời gian đã chọn!"); // TC_18
    soHopDong=dem; tongDoanhThu=tong;
}
void BaoCaoThongKe::xuatFile(const string& file) const {
    ofstream f(file);
    f<<"BAO CAO THONG KE HE THONG KET NOI GIA SU\nTu ngay: "<<tuNgay<<"\nDen ngay: "<<denNgay
     <<"\nSo hop dong: "<<soHopDong<<"\nTong doanh thu phi ket noi: "<<fixed<<setprecision(0)
     <<tongDoanhThu<<"d\n";
}

// ---- GHI FILE dulieu_v2.txt (đã bỏ khuVuc) ----
void QuanLyHeThong::ghiFile() const {
    ofstream f(fileDuLieu);
    if(!f) return;
    for(const auto& nd: dsNguoiDung){
        f<<"NGUOIDUNG|"<<vaiTroStr(nd->vaiTro())<<"|"<<nd->getMaNguoiDung()<<"|"<<nd->getHoTen()
         <<"|"<<nd->getSoDienThoai()<<"|"<<nd->getTenDangNhap()<<"|"<<nd->getMatKhau()<<"|"<<(nd->getBiKhoa()?1:0);
        if(nd->vaiTro()==VaiTro::PHU_HUYNH) f<<"|"<<static_cast<const PhuHuynh*>(nd.get())->getDiaChi();
        f<<"\n";
    }
    for(const auto& nd: dsNguoiDung) if(nd->vaiTro()==VaiTro::GIA_SU){
        const GiaSu* gs=static_cast<const GiaSu*>(nd.get()); const HoSoGiaSu& hs=gs->getHoSo();
        f<<"HOSO|"<<hs.getMaHoSo()<<"|"<<gs->getMaNguoiDung()<<"|"<<hs.getMonDay()<<"|"<<hs.getTrinhDo()
         <<"|"<<(int)hs.getTrangThai()<<"\n";
    }
    for(const auto& yc: dsYeuCau)
        f<<"YEUCAU|"<<yc->getMaYeuCau()<<"|"<<yc->getMaPhuHuynh()<<"|"<<yc->getMonLoc()<<"|"<<yc->getCapHoc()
         <<"|"<<(long)yc->getHocPhiDeXuat()<<"\n";
    for(const auto& dk: dsDangKy)
        f<<"DANGKY|"<<dk->getMaDangKy()<<"|"<<dk->getMaGiaSu()<<"|"<<dk->getMaYeuCau()<<"|"<<dk->getNgayDangKy()
         <<"|"<<(int)dk->getTrangThai()<<"\n";
    for(const auto& hd: dsHopDong)
        f<<"HOPDONG|"<<hd->getMaHopDong()<<"|"<<hd->getMaYeuCau()<<"|"<<hd->getMaGiaSu()<<"|"<<hd->getMaPhuHuynh()
         <<"|"<<hd->getNgayTao()<<"|"<<hd->getNgayHoanThanh()<<"|"<<(long)hd->getPhiDichVu()<<"\n";
    for(const auto& tt: dsThanhToan)
        f<<"THANHTOAN|"<<tt->getMaThanhToan()<<"|"<<tt->getMaHopDong()<<"|"<<tt->getNgay()<<"|"<<(long)tt->getSoTien()
         <<"|"<<tt->getHinhThuc()<<"\n";
    for(const auto& dg: dsDanhGia)
        f<<"DANHGIA|"<<dg->getMaHopDong()<<"|"<<dg->getMaGiaSu()<<"|"<<dg->getDiem()<<"|"<<dg->getNhanXet()
         <<"|"<<dg->getNgay()<<"\n";
}

// ---- ĐỌC FILE dulieu_v2.txt (pass 2 gắn DanhGia vào GiaSu) ----
void QuanLyHeThong::docFile(){
    ifstream f(fileDuLieu);
    if(!f) return;
    dsNguoiDung.clear(); dsYeuCau.clear(); dsDangKy.clear();
    dsHopDong.clear(); dsThanhToan.clear(); dsDanhGia.clear();
    demND=demYC=demHD=demTT=demDK=0;
    vector<string> dong; string line;
    while(getline(f,line)) if(!line.empty()) dong.push_back(line);
    auto soTuMa=[](const string& ma){ int v=0; for(char c: ma) if(isdigit((unsigned char)c)) v=v*10+(c-'0'); return v; };
    for(auto& ln: dong){
        auto a=tach(ln); if(a.empty()) continue;
        const string& tag=a[0];
        if(tag=="NGUOIDUNG" && a.size()>=8){
            VaiTro vt = a[1]=="ADMIN"?VaiTro::ADMIN : a[1]=="PHU_HUYNH"?VaiTro::PHU_HUYNH : VaiTro::GIA_SU;
            unique_ptr<NguoiDung> nd;
            if(vt==VaiTro::ADMIN)          nd=make_unique<Admin>(a[2],a[3],a[4],a[5],a[6]);
            else if(vt==VaiTro::PHU_HUYNH) nd=make_unique<PhuHuynh>(a[2],a[3],a[4],a[5],a[6], a.size()>8?a[8]:"");
            else                           nd=make_unique<GiaSu>(a[2],a[3],a[4],a[5],a[6]);
            nd->setBiKhoa(a[7]=="1");
            themNguoiDung(move(nd));
            demND=max(demND, soTuMa(a[2]));
        } else if(tag=="HOSO" && a.size()>=6){
            if(GiaSu* gs=getGiaSu(a[2])){
                gs->taoHoSo(a[3],a[4]);
                int viTriTrangThai = (a.size()>=7 ? 6 : 5); // hỗ trợ format cũ: HOSO|...|hocPhi|trangThai
                gs->getHoSo().setTrangThai((TrangThaiDuyet)stoi(a[viTriTrangThai]));
            }
        } else if(tag=="YEUCAU" && a.size()>=6){
            themYeuCau(make_unique<YeuCauTimGiaSu>(a[1],a[2],a[3],a[4], stod(a[5])));
            demYC=max(demYC, soTuMa(a[1]));
        } else if(tag=="DANGKY" && a.size()>=6){
            themDangKy(make_unique<DangKyNhanLop>(a[1],a[2],a[3],a[4]));
            dsDangKy.back()->setTrangThai((TrangThaiDuyet)stoi(a[5]));
            if(YeuCauTimGiaSu* yc=getYeuCau(a[3])) yc->themDangKy(dsDangKy.back().get());
            demDK=max(demDK, soTuMa(a[1]));
        } else if(tag=="HOPDONG" && a.size()>=8){
            themHopDong(make_unique<HopDong>(a[1],a[2],a[3],a[4],a[5], stod(a[7])));
            if(!a[6].empty()) dsHopDong.back()->setNgayHoanThanh(a[6]);
            demHD=max(demHD, soTuMa(a[1]));
        } else if(tag=="THANHTOAN" && a.size()>=6){
            themThanhToan(make_unique<ThanhToan>(a[1],a[2],a[3], stod(a[4]), a[5]));
            demTT=max(demTT, soTuMa(a[1]));
        }
    }
    for(auto& ln: dong){
        auto a=tach(ln);
        if(a.size()>=6 && a[0]=="DANHGIA"){
            DanhGia dg(a[1],a[2], stoi(a[3]), a[4], a[5]);
            themDanhGiaHeThong(make_unique<DanhGia>(dg));
            if(GiaSu* gs=getGiaSu(a[2])) gs->napDanhGia(dg);
        }
    }
}

// ---- SEED-ON-FIRST-RUN: đọc file; nếu rỗng thì nạp mẫu rồi ghi ngay ----
void QuanLyHeThong::seedOnFirstRun(){
    docFile();
    if(!dsNguoiDung.empty()) return;
    auto soTuMa=[](const string& ma){ int v=0; for(char c: ma) if(isdigit((unsigned char)c)) v=v*10+(c-'0'); return v; };
    auto themGS=[&](const string& ma,const string& ten,const string& sdt,const string& tenDN,
                    const string& mon,const string& td,double hp,TrangThaiDuyet tt){
        auto g=make_unique<GiaSu>(ma,ten,sdt,tenDN,"123456");
        g->taoHoSo(mon,td,hp); g->getHoSo().setTrangThai(tt);
        themNguoiDung(move(g));
    };
    // 1 Admin + 3 Phụ huynh
    themNguoiDung(make_unique<Admin>("ND001","Quan Tri Vien","0900000000","admin","123456"));
    themNguoiDung(make_unique<PhuHuynh>("ND002","Phu Huynh A","0912345678","phuhuynh01","123456","12 Le Loi, Q1"));
    themNguoiDung(make_unique<PhuHuynh>("ND003","Phu Huynh B","0912345679","phuhuynh02","123456","45 Nguyen Hue, Q1"));
    themNguoiDung(make_unique<PhuHuynh>("ND007","Phu Huynh C","0912345680","phuhuynh03","123456","88 Tran Phu, Q5"));
    // 8 Gia sư (1 người chờ duyệt để demo FR09)
    themGS("ND004","Gia Su Toan","0922222222","giasu01","Toan","Dai hoc",300000,TrangThaiDuyet::DA_DUYET);
    themGS("ND005","Gia Su Ly","0933333333","giasu02","Ly","Thac si",350000,TrangThaiDuyet::DA_DUYET);
    themGS("ND006","Gia Su Anh","0944444444","giasu03","Anh","Dai hoc",280000,TrangThaiDuyet::DA_DUYET);
    themGS("ND008","Gia Su Hoa","0955555555","giasu04","Hoa","Dai hoc",320000,TrangThaiDuyet::DA_DUYET);
    themGS("ND009","Gia Su Van","0966666666","giasu05","Van","Cu nhan",250000,TrangThaiDuyet::CHO_DUYET);
    themGS("ND010","Gia Su Toan 2","0977777777","giasu06","Toan","Dai hoc",320000,TrangThaiDuyet::DA_DUYET);
    themGS("ND011","Gia Su Ly 2","0988888888","giasu07","Ly","Dai hoc",330000,TrangThaiDuyet::DA_DUYET);
    themGS("ND012","Gia Su Anh 2","0999999999","giasu08","Anh","Thac si",300000,TrangThaiDuyet::DA_DUYET);
    demND=12;

    // Yêu cầu (một số đã chốt, một số đang mở & CÓ ứng viên)
    auto yc=[&](const string& ma,const string& maPH,const string& mon,const string& cap,double hp){
        themYeuCau(make_unique<YeuCauTimGiaSu>(ma,maPH,mon,cap,hp)); demYC=max(demYC, soTuMa(ma));
    };
    yc("YC001","ND002","Toan","Lop 10",200000);
    yc("YC002","ND002","Ly","Lop 12",250000);
    yc("YC003","ND003","Hoa","Lop 11",220000);
    yc("YC004","ND002","Anh","Lop 9",300000);
    yc("YC005","ND003","Toan","Lop 8",210000);
    yc("YC006","ND007","Hoa","Lop 10",230000);
    yc("YC007","ND007","Hoa","Lop 6",310000);
    yc("YC008","ND003","Anh","Lop 7",290000);
    yc("YC009","ND007","Toan","Lop 11",320000);
    yc("YC010","ND002","Toan","Lop 10",310000);
    yc("YC011","ND003","Ly","Lop 12",340000);
    yc("YC012","ND007","Anh","Lop 8",300000);
    yc("YC013","ND007","Toan","Lop 7",280000);
    yc("YC014","ND003","Ly","Lop 9",320000);
    yc("YC015","ND002","Anh","Lop 11",310000);

    auto xong=[&](const string& maHD,const string& maYC,const string& maGS,const string& maPH,
                  double hp,int diem,const string& nx){
        double p=HopDong::tinhPhiDichVu(hp);
        auto hd=make_unique<HopDong>(maHD,maYC,maGS,maPH,ngayHomNay(30),p);
        hd->setNgayHoanThanh(ngayHomNay(2));
        themHopDong(move(hd)); demHD=max(demHD, soTuMa(maHD));
        themThanhToan(make_unique<ThanhToan>("TT_"+maHD, maHD, ngayHomNay(30), p, "Chuyen khoan"));
        DanhGia dg(maHD,maGS,diem,nx,ngayHomNay(2));
        themDanhGiaHeThong(make_unique<DanhGia>(dg));
        if(GiaSu* g=getGiaSu(maGS)) g->napDanhGia(dg);
    };
    auto dangDay=[&](const string& maHD,const string& maYC,const string& maGS,const string& maPH,double hp){
        double p=HopDong::tinhPhiDichVu(hp);
        themHopDong(make_unique<HopDong>(maHD,maYC,maGS,maPH,ngayHomNay(3),p)); demHD=max(demHD, soTuMa(maHD));
        themThanhToan(make_unique<ThanhToan>("TT_"+maHD, maHD, ngayHomNay(3), p, "Chuyen khoan"));
    };
    // HĐ đã hoàn thành + đánh giá (cho BXH & demo đánh giá)
    xong("HD001","YC001","ND004","ND002",200000,5,"Day nhiet tinh, hieu qua");
    xong("HD002","YC002","ND005","ND002",250000,4,"Chuan, dung gio");
    xong("HD003","YC003","ND008","ND003",220000,5,"Rat tot, be thich");
    xong("HD005","YC005","ND004","ND003",210000,4,"On, co tang them bai tap");
    xong("HD006","YC006","ND008","ND007",230000,4,"Ok, lich hoc linh hoat");
    xong("HD008","YC013","ND010","ND007",280000,5,"Giai thich de hieu");
    xong("HD009","YC014","ND011","ND003",320000,4,"Bai tap phong phu");
    xong("HD010","YC015","ND012","ND002",310000,5,"Chuyen nghiep");
    // HĐ đang dạy (chưa đủ 1 tháng -> chưa đánh giá được)
    dangDay("HD007","YC012","ND012","ND007",300000);

    // Ứng viên cho các yêu cầu ĐANG MỞ (để phụ huynh có danh sách chọn, một số có 2 ứng viên)
    auto ungTuyen=[&](const string& maYC,const string& maGS){
        auto dk=make_unique<DangKyNhanLop>(maDangKyMoi(), maGS, maYC, ngayHomNay(1));
        if(YeuCauTimGiaSu* y=getYeuCau(maYC)) y->themDangKy(dk.get());
        themDangKy(move(dk));
    };
    ungTuyen("YC004","ND006"); ungTuyen("YC004","ND012");
    ungTuyen("YC007","ND008");
    ungTuyen("YC008","ND006"); ungTuyen("YC008","ND012");
    ungTuyen("YC009","ND004"); ungTuyen("YC009","ND010");
    ungTuyen("YC010","ND010");
    ungTuyen("YC011","ND005"); ungTuyen("YC011","ND011");

    ghiFile();
}

// ---------------------- GIA SƯ: đăng ký nhận lớp (FR07) ----------------------
void GiaSu::dangKyNhanLop(const string& maYC){
    YeuCauTimGiaSu* yc = heThong->getYeuCau(maYC);
    if(!yc) throw DoiTuongKhongTonTaiException("Mã yêu cầu tìm gia sư không tồn tại trên hệ thống!"); // TC_11
    if(hoSo.getTrangThai()!=TrangThaiDuyet::DA_DUYET)
        throw TrangThaiKhongHopLeException("Hồ sơ gia sư chưa được Admin duyệt, chưa thể nhận lớp!");
    for(auto* dk: heThong->dangKyCuaYeuCau(maYC))
        if(dk->getMaGiaSu()==maNguoiDung) throw TrungLapDuLieuException("Bạn đã đăng ký nhận lớp này rồi!");
    string ma=heThong->maDangKyMoi();
    auto dk=make_unique<DangKyNhanLop>(ma, maNguoiDung, maYC, ngayHomNay());
    yc->themDangKy(dk.get());
    heThong->themDangKy(move(dk));
    cout<<Mau::XANHLA<<"  -> Đăng ký nhận lớp "<<ma<<" cho yêu cầu "<<maYC<<" thành công!\n"<<Mau::RESET;
}

// ---------------------- PHỤ HUYNH: tìm / tạo / xem --------------------------
void PhuHuynh::timKiemGiaSu(const string& mon){          // mon="" -> tất cả
    cout<<"  Kết quả tìm gia sư" << (mon.empty()? " (tất cả môn):":" (môn "+mon+"):") << "\n";
    vector<const GiaSu*> ds;
    for(const auto& nd: heThong->getDsNguoiDung()){
        if(nd->vaiTro()!=VaiTro::GIA_SU) continue;
        const GiaSu* gs=static_cast<const GiaSu*>(nd.get());
        const HoSoGiaSu& hs=gs->getHoSo();
        if(hs.getTrangThai()!=TrangThaiDuyet::DA_DUYET) continue;
        if(!mon.empty() && hs.getMonDay()!=mon) continue;
        ds.push_back(gs);
    }
    if(ds.empty()){ cout<<Mau::VANG<<"   (không có gia sư phù hợp)\n"<<Mau::RESET; return; }
    int i=1;
    for(const GiaSu* gs: ds){
        const HoSoGiaSu& hs=gs->getHoSo();
        cout<<Mau::CAM<<"    "<<i++<<". "<<Mau::RESET<<gs->getHoTen()<<" ("<<gs->getTenDangNhap()<<")"
            <<" | SĐT: "<<gs->getSoDienThoai()
            <<" | Môn: "<<hs.getMonDay()
            <<" | Trình độ: "<<hs.getTrinhDo()
            <<" | Điểm: "<<fixed<<setprecision(1)<<gs->getDiemTB()<<"* ("<<gs->getSoLuotDanhGia()<<" lượt)\n";
    }
    cout<<Mau::XANHDUONG<<"  Chọn số để xem chi tiết hồ sơ/đánh giá (0 = quay lại).\n"<<Mau::RESET;
    int c=heThong->chonChiSo((int)ds.size());
    if(c==0) return;
    const GiaSu* gs=ds[c-1];
    const HoSoGiaSu& hs=gs->getHoSo();
    cout<<Mau::CYAN<<"\n--- CHI TIẾT GIA SƯ: "<<gs->getHoTen()<<" ---\n"<<Mau::RESET;
    cout<<"  Mã gia sư      : "<<gs->getMaNguoiDung()<<"\n";
    cout<<"  Tên đăng nhập  : "<<gs->getTenDangNhap()<<"\n";
    cout<<"  SĐT            : "<<gs->getSoDienThoai()<<"\n";
    cout<<"  Hồ sơ          : "<<hs.getMonDay()<<" | Trình độ: "<<hs.getTrinhDo()<<" | "<<ttDuyetStr(hs.getTrangThai())<<"\n";
    cout<<"  Điểm đánh giá  : "<<fixed<<setprecision(1)<<gs->getDiemTB()<<"* ("<<gs->getSoLuotDanhGia()<<" lượt)\n";
    const auto& dgs=gs->getDsDanhGia();
    if(dgs.empty()) cout<<Mau::VANG<<"  (chưa có đánh giá nào)\n"<<Mau::RESET;
    else{
        cout<<"  Các lượt đánh giá/note:\n";
        for(const auto& dg: dgs){ cout<<"   - "; dg.printInfo(cout); cout<<"\n"; }
    }
}
void PhuHuynh::taoYeuCau(const string& mon, const string& cap, double hp){
    auto yc=make_unique<YeuCauTimGiaSu>(heThong->maYeuCauMoi(), maNguoiDung, mon, cap, hp); // TC_12 nếu hp<=0
    string ma=yc->getMaYeuCau();
    heThong->themYeuCau(move(yc));
    cout<<Mau::XANHLA<<"  -> Đã tạo yêu cầu "<<ma<<" và đẩy lên hệ thống (chờ gia sư ứng tuyển).\n"<<Mau::RESET;
}
// ------- PHỤ HUYNH: chốt ứng viên (FR10) -> sinh HopDong + ThanhToan -------
void PhuHuynh::chapNhanUngVien(const string& maYC, const string& maGS){
    YeuCauTimGiaSu* yc=heThong->getYeuCau(maYC);
    if(!yc) throw DoiTuongKhongTonTaiException("Mã hợp đồng/yêu cầu không tồn tại hoặc không thuộc quyền quản lý của bạn!"); // TC_15
    if(yc->getMaPhuHuynh()!=maNguoiDung) throw ThaoTacKhongHopLeException("Yêu cầu không thuộc quyền quản lý của bạn!");
    if(heThong->daCoHopDong(maYC))
        throw TrangThaiKhongHopLeException("Yêu cầu đã tạo hợp đồng, không được chốt lại!");
    DangKyNhanLop* chon=nullptr;
    for(auto* dk: heThong->dangKyCuaYeuCau(maYC)) if(dk->getMaGiaSu()==maGS) chon=dk;
    if(!chon) throw ThaoTacKhongHopLeException("Gia sư này chưa đăng ký nhận lớp của yêu cầu!");
    if(!heThong->getGiaSu(maGS)) throw DoiTuongKhongTonTaiException("Không tìm thấy gia sư!");
    double phi=HopDong::tinhPhiDichVu(yc->getHocPhiDeXuat());   // TC_14: phí = 3 x học phí
    string maHD=heThong->maHopDongMoi();
    heThong->themHopDong(make_unique<HopDong>(maHD, maYC, maGS, maNguoiDung, ngayHomNay(), phi));
    string maTT=heThong->maThanhToanMoi();
    heThong->themThanhToan(make_unique<ThanhToan>(maTT, maHD, ngayHomNay(), phi, "Chuyen khoan")); // FR11 tự sinh
    chon->setTrangThai(TrangThaiDuyet::DA_DUYET);
    for(auto* dk: heThong->dangKyCuaYeuCau(maYC)) if(dk!=chon) dk->setTrangThai(TrangThaiDuyet::TU_CHOI);
    cout<<Mau::XANHLA<<"  -> Chốt hợp đồng "<<maHD<<". Phí kết nối = 3 x "<<tien(yc->getHocPhiDeXuat())
        <<" = "<<tien(phi)<<"d. Thanh toán "<<maTT<<" đã tạo tự động.\n"<<Mau::RESET;
    cout<<Mau::CYAN<<"     Bạn có thể vào mục 'Xem lớp học hiện tại' để xem đầy đủ thông tin lớp vừa ghép.\n"<<Mau::RESET;
}
// ---------------- PHỤ HUYNH: đánh giá gia sư (FR05) -------------------------
void PhuHuynh::danhGia(const string& maHD, int diem, const string& nx){
    HopDong* hd=heThong->getHopDong(maHD);
    if(!hd || hd->getMaPhuHuynh()!=maNguoiDung)
        throw DoiTuongKhongTonTaiException("Mã hợp đồng không tồn tại hoặc không thuộc quyền quản lý của bạn!");
    if(!hd->duDieuKienDanhGia())                              // TC_19: chưa đủ 1 tháng
        throw TrangThaiKhongHopLeException("Chỉ được đánh giá sau khi hợp đồng đã dạy đủ 1 tháng!");
    DanhGia dg(maHD, hd->getMaGiaSu(), diem, nx, ngayHomNay()); // setDiem validate 1..5 (TC_16)
    heThong->themDanhGiaHeThong(make_unique<DanhGia>(dg));
    if(GiaSu* gs=heThong->getGiaSu(hd->getMaGiaSu())) gs->themDanhGia(dg);
    cout<<Mau::XANHLA<<"  -> Cảm ơn! Đánh giá đã được ghi nhận.\n"<<Mau::RESET;
}

// ---------------------- ADMIN: quản lý tài khoản (FR08) ---------------------
void Admin::quanLyTaiKhoan(){
    while(true){
        cout<<Mau::XANHDUONG<<"\n--- DANH SÁCH TÀI KHOẢN ---\n"<<Mau::RESET;
        int i=1; for(const auto& nd: heThong->getDsNguoiDung()){ cout<<"  "<<i++<<". "; nd->printInfo(cout); cout<<"\n"; }
        cout<<"  1. Khóa/Mở khóa tài khoản   0. Quay lại\n";
        int chon=nhapSo("  Chọn: ");
        if(chon==0) break;
        if(chon==1){
            NguoiDung* nd=heThong->chonNguoiDung();       // liệt kê + chọn số
            if(!nd) continue;
            if(nd==this) throw ThaoTacKhongHopLeException("Bạn không thể tự khóa tài khoản Admin đang đăng nhập!"); // TC_09
            nd->setBiKhoa(!nd->getBiKhoa());
            cout<<Mau::XANHLA<<"  -> Tài khoản "<<nd->getTenDangNhap()<<" giờ "<<(nd->getBiKhoa()?"ĐÃ BỊ KHÓA":"ĐÃ MỞ KHÓA")<<".\n"<<Mau::RESET;
            heThong->ghiFile();
        }
    }
}
// ---------------------- ADMIN: duyệt hồ sơ (FR09) ---------------------------
void Admin::duyetHoSo(GiaSu& gs, bool dongY){
    gs.getHoSo().setTrangThai(dongY?TrangThaiDuyet::DA_DUYET:TrangThaiDuyet::TU_CHOI);
    cout<<Mau::XANHLA<<"  -> Đã "<<(dongY?"DUYỆT":"TỪ CHỐI")<<" hồ sơ của "<<gs.getHoTen()<<".\n"<<Mau::RESET;
}
// ----------------- ADMIN: xác nhận hợp đồng đã dạy đủ 1 tháng ---------------
// (ĐÃ BỎ) việc chốt "hoàn thành" giờ TỰ ĐỘNG theo ngày thật (>= 30 ngày) trong HopDong::duDieuKienDanhGia().

// ============================================================================
//  HELPER: CHỌN TỪ DANH SÁCH (thay cho nhập mã) - trả về con trỏ hoặc nullptr
// ============================================================================
int QuanLyHeThong::chonChiSo(int n){
    if(n<=0) return 0;
    int c=nhapSo("  Chọn số (0 = huỷ): ");
    if(c<0 || c>n){ cout<<Mau::DO<<"  Lựa chọn không hợp lệ!\n"<<Mau::RESET; return 0; }
    return c;
}
NguoiDung* QuanLyHeThong::chonNguoiDung(){
    if(dsNguoiDung.empty()){ cout<<Mau::VANG<<"  (chưa có tài khoản)\n"<<Mau::RESET; return nullptr; }
    cout<<Mau::XANHDUONG<<"  Chọn tài khoản:\n"<<Mau::RESET;
    int i=1; for(const auto& nd: dsNguoiDung){ cout<<Mau::CAM<<"    "<<i++<<". "<<Mau::RESET; nd->printInfo(cout); cout<<"\n"; }
    int c=chonChiSo((int)dsNguoiDung.size());
    return c==0?nullptr:dsNguoiDung[c-1].get();
}
GiaSu* QuanLyHeThong::chonGiaSu(){
    vector<GiaSu*> ds;
    for(auto& nd: dsNguoiDung) if(nd->vaiTro()==VaiTro::GIA_SU) ds.push_back(static_cast<GiaSu*>(nd.get()));
    if(ds.empty()){ cout<<Mau::VANG<<"  (chưa có gia sư)\n"<<Mau::RESET; return nullptr; }
    cout<<Mau::XANHDUONG<<"  Chọn gia sư:\n"<<Mau::RESET;
    int i=1;
    for(auto* gs: ds){
        bool chua = gs->getHoSo().getMaHoSo().empty();
        string st = chua ? "CHUA TAO HO SO" : ttDuyetStr(gs->getHoSo().getTrangThai());
        cout<<Mau::CAM<<"    "<<i++<<". "<<Mau::RESET<<gs->getHoTen()<<" | mon "<<(chua?"-":gs->getHoSo().getMonDay())
            <<" | TD: "<<(chua?"-":gs->getHoSo().getTrinhDo())<<" | "<<st<<"\n";
    }
    int c=chonChiSo((int)ds.size());
    return c==0?nullptr:ds[c-1];
}

HopDong* QuanLyHeThong::chonHopDongCuaPhuHuynh(const string& maPH){
    vector<HopDong*> ds;
    for(auto& hd: dsHopDong) if(hd->getMaPhuHuynh()==maPH && hd->duDieuKienDanhGia()) ds.push_back(hd.get());
    if(ds.empty()){ cout<<Mau::VANG<<"  (không có hợp đồng nào đã dạy đủ 1 tháng để đánh giá)\n"<<Mau::RESET; return nullptr; }
    auto timYC=[&](const string& ma)->YeuCauTimGiaSu*{ for(auto& yc: dsYeuCau) if(yc->getMaYeuCau()==ma) return yc.get(); return nullptr; };
    cout<<Mau::XANHDUONG<<"  Chọn hợp đồng đã dạy đủ 1 tháng để đánh giá:\n"<<Mau::RESET;
    int i=1;
    for(auto* hd: ds){
        GiaSu* gs=getGiaSu(hd->getMaGiaSu());
        YeuCauTimGiaSu* yc=timYC(hd->getMaYeuCau());
        cout<<Mau::CAM<<"    "<<i++<<". "<<Mau::RESET<<hd->getMaHopDong()
            <<" | "<<(yc?yc->getMonLoc():"?")<<" "<<(yc?yc->getCapHoc():"?")
            <<" | Gia sư: "<<(gs?gs->getHoTen():hd->getMaGiaSu())
            <<" | SĐT: "<<(gs?gs->getSoDienThoai():"?")
            <<" | Điểm: "<<(gs?tien(gs->getDiemTB()):"?")<<"* ("<<(gs?gs->getSoLuotDanhGia():0)<<" lượt)"
            <<" | PhiDV "<<tien(hd->getPhiDichVu())<<"d\n";
    }
    int c=chonChiSo((int)ds.size());
    return c==0?nullptr:ds[c-1];
}
YeuCauTimGiaSu* QuanLyHeThong::chonYeuCauCuaPhuHuynh(const string& maPH){
    vector<YeuCauTimGiaSu*> ds;
    for(auto& yc: dsYeuCau) if(yc->getMaPhuHuynh()==maPH && !daCoHopDong(yc->getMaYeuCau())) ds.push_back(yc.get());
    if(ds.empty()){ cout<<Mau::VANG<<"  (bạn chưa có yêu cầu nào)\n"<<Mau::RESET; return nullptr; }
    cout<<Mau::XANHDUONG<<"  Chọn yêu cầu của bạn:\n"<<Mau::RESET;
    int i=1; for(auto* yc: ds){ cout<<Mau::CAM<<"    "<<i++<<". "<<Mau::RESET; yc->printInfo(cout); cout<<"\n"; }
    int c=chonChiSo((int)ds.size());
    return c==0?nullptr:ds[c-1];
}
// Khớp gia sư <-> yêu cầu: cùng môn dạy. Không lọc theo học phí để gia sư thấy đủ request cùng môn.
bool QuanLyHeThong::khop(const GiaSu* gs, const YeuCauTimGiaSu* yc){
    return gs->getHoSo().getMonDay() == yc->getMonLoc();
}
YeuCauTimGiaSu* QuanLyHeThong::chonYeuCauMo(GiaSu* gs){
    vector<YeuCauTimGiaSu*> ds;
    for(auto& yc: dsYeuCau) if(!daCoHopDong(yc->getMaYeuCau()) && khop(gs, yc.get())) ds.push_back(yc.get());
    if(ds.empty()){
        cout<<Mau::VANG<<"  (không có yêu cầu đang mở nào cùng môn "<<gs->getHoSo().getMonDay()<<")\n"<<Mau::RESET;
        return nullptr;
    }
    cout<<Mau::XANHDUONG<<"  Chọn yêu cầu cùng môn để nhận lớp:\n"<<Mau::RESET;
    int i=1;
    for(auto* yc: ds){
        bool daDangKy=false;
        for(auto* dk: dangKyCuaYeuCau(yc->getMaYeuCau())) if(dk->getMaGiaSu()==gs->getMaNguoiDung()) daDangKy=true;
        PhuHuynh* ph=nullptr;
        for(auto& nd: dsNguoiDung) if(nd->vaiTro()==VaiTro::PHU_HUYNH && nd->getMaNguoiDung()==yc->getMaPhuHuynh()) ph=static_cast<PhuHuynh*>(nd.get());
        cout<<Mau::CAM<<"    "<<i++<<". "<<Mau::RESET; yc->printInfo(cout);
        cout<<" | Phụ huynh: "<<(ph?ph->getHoTen():yc->getMaPhuHuynh())
            <<" | Nơi học: "<<(ph?ph->getDiaChi():"?")
            <<" | Trạng thái của bạn: "<<(daDangKy?"ĐÃ ĐĂNG KÝ":"CHƯA ĐĂNG KÝ")<<"\n";
    }
    int c=chonChiSo((int)ds.size());
    return c==0?nullptr:ds[c-1];
}
GiaSu* QuanLyHeThong::chonUngVien(const string& maYC){
    vector<GiaSu*> ds;
    for(auto* dk: dangKyCuaYeuCau(maYC)){ GiaSu* gs=getGiaSu(dk->getMaGiaSu()); if(gs) ds.push_back(gs); }
    if(ds.empty()){ cout<<Mau::VANG<<"  (chưa có gia sư nào đăng ký nhận lớp)\n"<<Mau::RESET; return nullptr; }
    cout<<Mau::XANHDUONG<<"  Chọn ứng viên để chốt hợp đồng:\n"<<Mau::RESET;
    int i=1;
    for(auto* gs: ds){
        const HoSoGiaSu& hs=gs->getHoSo();
        cout<<Mau::CAM<<"    "<<i++<<". "<<Mau::RESET<<gs->getHoTen()
            <<" | SĐT: "<<gs->getSoDienThoai()
            <<" | Môn: "<<hs.getMonDay()
            <<" | Trình độ: "<<hs.getTrinhDo()
            <<" | Hồ sơ: "<<ttDuyetStr(hs.getTrangThai())
            <<" | Điểm: "<<fixed<<setprecision(1)<<gs->getDiemTB()<<"* ("<<gs->getSoLuotDanhGia()<<" lượt)\n";
        const auto& dgs=gs->getDsDanhGia();
        if(dgs.empty()){
            cout<<"       Đánh giá gần đây: chưa có đánh giá\n";
        } else {
            int dem=0;
            cout<<"       Đánh giá gần đây:\n";
            for(auto it=dgs.rbegin(); it!=dgs.rend() && dem<2; ++it, ++dem){
                cout<<"         - "<<it->getDiem()<<"* | "<<it->getNhanXet()<<" | "<<it->getNgay()<<"\n";
            }
        }
    }
    int c=chonChiSo((int)ds.size());
    return c==0?nullptr:ds[c-1];
}

// ---- BXH gia sư: copy ra vector<GiaSu>, sort bằng operator<, tô màu ----
void QuanLyHeThong::xemBXH(){
    vector<GiaSu*> ds;
    for(auto& nd: dsNguoiDung) if(nd->vaiTro()==VaiTro::GIA_SU) ds.push_back(static_cast<GiaSu*>(nd.get()));
    sort(ds.begin(), ds.end(), [](const GiaSu* a, const GiaSu* b){ return *a < *b; }); // operator<
    while(true){
        cout<<Mau::VANG<<"\n===== BẢNG XẾP HẠNG GIA SƯ (theo điểm uy tín) =====\n"<<Mau::RESET;
        int rank=1;
        for(auto* gs: ds){
            string medal = rank==1?Mau::VANG+"[VANG]"+Mau::RESET : rank==2?Mau::CYAN+"[BAC ]"+Mau::RESET
                          : rank==3?Mau::DO+"[DONG]"+Mau::RESET : "      ";
            cout<<"  "<<medal<<" #"<<rank++<<" | "<<*gs<<"\n";
        }
        int c=chonChiSo((int)ds.size());
        if(c==0) break;
        GiaSu* gs=ds[c-1];
        cout<<Mau::CYAN<<"\n--- CHI TIẾT GIA SƯ: "<<gs->getHoTen()<<" ---\n"<<Mau::RESET;
        cout<<"  Môn: "<<gs->getHoSo().getMonDay()<<" | Trình độ: "<<gs->getHoSo().getTrinhDo()
            <<" | Điểm TB: "<<fixed<<setprecision(1)<<gs->getDiemTB()<<"* ("<<gs->getSoLuotDanhGia()<<" lượt)\n";
        const auto& dgs=gs->getDsDanhGia();
        if(dgs.empty()) cout<<Mau::VANG<<"  (chưa có đánh giá nào)\n"<<Mau::RESET;
        else { cout<<"  Các lượt đánh giá:\n"; for(const auto& d: dgs){ cout<<"   + "; d.printInfo(cout); cout<<"\n"; } }
    }
}

// ---------------- XEM LỚP HỌC HIỆN TẠI (FR06b) -------------------------
void QuanLyHeThong::xemLopHocHienTai(const string& maTaiKhoan, VaiTro vaiTro){
    vector<HopDong*> ds;
    if(vaiTro == VaiTro::PHU_HUYNH){
        for(auto& hd: dsHopDong) if(hd->getMaPhuHuynh()==maTaiKhoan) ds.push_back(hd.get());
    } else {
        for(auto& hd: dsHopDong) if(hd->getMaGiaSu()==maTaiKhoan) ds.push_back(hd.get());
    }
    if(ds.empty()){
        cout<<Mau::VANG<<"  (chưa có lớp học nào đã ghép thành công)\n"<<Mau::RESET;
        return;
    }
    auto timNguoiDung=[&](const string& ma)->NguoiDung*{
        for(auto& nd: dsNguoiDung) if(nd->getMaNguoiDung()==ma) return nd.get();
        return nullptr;
    };
    auto timYeuCau=[&](const string& ma)->YeuCauTimGiaSu*{
        for(auto& yc: dsYeuCau) if(yc->getMaYeuCau()==ma) return yc.get();
        return nullptr;
    };
    auto timThanhToan=[&](const string& maHD)->ThanhToan*{
        for(auto& tt: dsThanhToan) if(tt->getMaHopDong()==maHD) return tt.get();
        return nullptr;
    };

    cout<<Mau::XANHLA<<"\n===== LỚP HỌC CỦA BẠN (ĐÃ GHÉP THÀNH CÔNG) =====\n"<<Mau::RESET;
    for(auto* hd: ds){
        YeuCauTimGiaSu* yc=timYeuCau(hd->getMaYeuCau());
        NguoiDung* ndGS=timNguoiDung(hd->getMaGiaSu());
        NguoiDung* ndPH=timNguoiDung(hd->getMaPhuHuynh());
        GiaSu* gs=(ndGS && ndGS->vaiTro()==VaiTro::GIA_SU)?static_cast<GiaSu*>(ndGS):nullptr;
        PhuHuynh* ph=(ndPH && ndPH->vaiTro()==VaiTro::PHU_HUYNH)?static_cast<PhuHuynh*>(ndPH):nullptr;
        ThanhToan* tt=timThanhToan(hd->getMaHopDong());

        string mon=yc?yc->getMonLoc():(gs?gs->getHoSo().getMonDay():"?");
        string cap=yc?yc->getCapHoc():"?";
        string hocPhi=yc?tien(yc->getHocPhiDeXuat()):"?";
        string trinhDo=gs?gs->getHoSo().getTrinhDo():"?";
        string trangThai=hd->getNgayHoanThanh().empty()
            ? ("Đang dạy từ "+hd->getNgayTao()+" ("+to_string(max(0L, hd->soNgayDaDay()))+" ngày)")
            : ("Đã kết thúc " + hd->getNgayHoanThanh());

        cout<<Mau::CYAN<<"\n  ["<<hd->getMaHopDong()<<"] "<<mon<<" - "<<cap<<Mau::RESET<<"\n";
        cout<<"    Mã yêu cầu     : "<<hd->getMaYeuCau()<<"\n";
        cout<<"    Học phí/buổi   : "<<hocPhi<<"d\n";
        cout<<"    Phụ huynh      : "<<(ph?ph->getHoTen():hd->getMaPhuHuynh())
            <<" | SĐT: "<<(ph?ph->getSoDienThoai():"?")
            <<" | Nơi học: "<<(ph?ph->getDiaChi():"?")<<"\n";
        cout<<"    Gia sư         : "<<(gs?gs->getHoTen():hd->getMaGiaSu())
            <<" | SĐT: "<<(gs?gs->getSoDienThoai():"?")
            <<" | Trình độ: "<<trinhDo
            <<" | Điểm TB: "<<(gs?tien(gs->getDiemTB()):"?")<<"*\n";
        cout<<"    Ngày nhận lớp  : "<<hd->getNgayTao()<<"\n";
        cout<<"    Trạng thái     : "<<trangThai<<"\n";
        cout<<"    Phí kết nối    : "<<tien(hd->getPhiDichVu())<<"d\n";
        cout<<"    Thanh toán     : ";
        if(tt) cout<<tt->getMaThanhToan()<<" | "<<tt->getNgay()<<" | "<<tien(tt->getSoTien())<<"d | "<<tt->getHinhThuc()<<"\n";
        else cout<<"(chưa có dữ liệu thanh toán)\n";
    }
    cout<<Mau::RESET;
}

// ---- ĐA HÌNH: 3 lớp con override hienThiMenu(), điều phối về menu riêng ----
void Admin::hienThiMenu()   { heThong->menuAdmin(*this); }
void PhuHuynh::hienThiMenu(){ heThong->menuPhuHuynh(*this); }
void GiaSu::hienThiMenu()   { heThong->menuGiaSu(*this); }

// ---- Tự đăng ký tài khoản (Phụ huynh / Gia sư) tại màn hình đăng nhập ----
void QuanLyHeThong::dangKyTaiKhoanMoi(){
    cout<<Mau::TIM<<"\n--- ĐĂNG KÝ TÀI KHOẢN MỚI ---\n"<<Mau::RESET;
    int vt=nhapSo("  Bạn là: 1=Phụ huynh, 2=Gia sư (0=huỷ): ");
    if(vt!=1 && vt!=2) return;
    string ten=nhapDong("  Họ tên: ");
    string sdt=nhapDong("  SĐT: ");
    string tenDN=nhapDong("  Tên đăng nhập: ");
    string mk=nhapDong("  Mật khẩu: ");
    if(tenDangNhapTonTai(tenDN)) throw TrungLapDuLieuException("Tên đăng nhập đã tồn tại trong hệ thống!"); // TC_04
    if(!sdtHopLe(sdt)) throw DuLieuKhongHopLeException("Số điện thoại phải là chuỗi chữ số hợp lệ (10-11 số)!");      // TC_07
    string ma=maND();
    if(vt==1){ themNguoiDung(make_unique<PhuHuynh>(ma,ten,sdt,tenDN,mk,nhapDong("  Địa chỉ: "))); }
    else { string mon=chonMon("  Môn dạy:"); string td=nhapDong("  Trình độ: ");
           auto g=make_unique<GiaSu>(ma,ten,sdt,tenDN,mk); g->taoHoSo(mon,td); themNguoiDung(move(g)); }
    ghiFile();
    cout<<Mau::XANHLA<<"  -> Đăng ký thành công! Mã tài khoản: "<<ma<<". Hãy đăng nhập để sử dụng.\n"<<Mau::RESET;
}

// ------------------------------ MENU ADMIN ----------------------------------
void QuanLyHeThong::menuAdmin(Admin& ad){
    while(true){
        cout<<Mau::TIM<<"\n===== MENU ADMIN ("<<ad.getHoTen()<<") =====\n"<<Mau::RESET;
        cout<<Mau::MENU<<"  1. Quản lý tài khoản (FR08)\n  2. Duyệt hồ sơ gia sư (FR09)\n"
            <<"  3. Bảng xếp hạng gia sư (xem chi tiết)\n  4. Thống kê & báo cáo (FR12)\n  0. Đăng xuất\n"<<Mau::RESET;
        int c=nhapSo("  Chọn: ");
        try{
            if(c==0){ ghiFile(); break; }
            else if(c==1) ad.quanLyTaiKhoan();
            else if(c==2){
                GiaSu* gs=chonGiaSu();
                if(gs){ if(gs->getHoSo().getMaHoSo().empty()) cout<<Mau::VANG<<"  Gia sư này chưa tạo hồ sơ!\n"<<Mau::RESET;
                        else { ad.duyetHoSo(*gs, nhapSo("  1=Duyệt, 2=Từ chối: ")==1); ghiFile(); } }
            }
            else if(c==3) xemBXH();
            else if(c==4){ string tu=nhapDong("  Từ ngày (dd/mm/yyyy): "); string den=nhapDong("  Đến ngày (dd/mm/yyyy): ");
                           BaoCaoThongKe bc(tu,den); bc.lapBaoCao(dsHopDong, dsThanhToan);
                           cout<<"  Số hợp đồng: "<<bc.getSoHopDong()<<" | Tổng doanh thu phí: "<<tien(bc.getTongDoanhThu())<<"d\n";
                           bc.xuatFile("baocao.txt"); cout<<Mau::XANHLA<<"  -> Đã xuất baocao.txt\n"<<Mau::RESET; }
        } catch(const LoiHeThong& e){ cout<<Mau::DO<<"  [LỖI] "<<e.what()<<Mau::RESET<<"\n"; }
    }
}
// ----------------------------- MENU PHỤ HUYNH -------------------------------
void QuanLyHeThong::menuPhuHuynh(PhuHuynh& ph){
    while(true){
        cout<<Mau::TIM<<"\n===== MENU PHỤ HUYNH ("<<ph.getHoTen()<<") =====\n"<<Mau::RESET;
        cout<<Mau::MENU<<"  1. Tìm gia sư\n  2. Tạo yêu cầu tìm gia sư (FR03)\n  3. Xem ứng viên & chốt hợp đồng\n"
            <<"  4. Đánh giá gia sư (FR05)\n  5. Bảng xếp hạng gia sư\n  6. Xem lớp học hiện tại\n  7. Đổi mật khẩu (FR02)\n  0. Đăng xuất\n"<<Mau::RESET;
        int c=nhapSo("  Chọn: ");
        try{
            if(c==0){ ghiFile(); break; }
            else if(c==1){ string mon=chonMon("  Chọn môn cần tìm:", true); ph.timKiemGiaSu(mon); }
            else if(c==2){ string mon=chonMon("  Chọn môn:"); string cap=nhapDong("  Cấp/lớp: "); double hp=nhapDouble("  Học phí đề xuất: "); ph.taoYeuCau(mon,cap,hp); ghiFile(); }
            else if(c==3){ YeuCauTimGiaSu* yc=chonYeuCauCuaPhuHuynh(ph.getMaNguoiDung());
                           if(yc){ GiaSu* gs=chonUngVien(yc->getMaYeuCau());
                                   if(gs){ ph.chapNhanUngVien(yc->getMaYeuCau(), gs->getMaNguoiDung()); ghiFile(); } } }
            else if(c==4){ HopDong* hd=chonHopDongCuaPhuHuynh(ph.getMaNguoiDung());
                           if(hd){ int diem=nhapSo("  Điểm (1-5): "); string nx=nhapDong("  Nhận xét: ");
                                   ph.danhGia(hd->getMaHopDong(), diem, nx); ghiFile(); } }
            else if(c==5) xemBXH();
            else if(c==6) xemLopHocHienTai(ph.getMaNguoiDung(), VaiTro::PHU_HUYNH);
            else if(c==7){ string cu=nhapDong("  Mật khẩu hiện tại: "); string moi=nhapDong("  Mật khẩu mới: ");
                           ph.doiMatKhau(cu,moi); cout<<Mau::XANHLA<<"  -> Đổi mật khẩu thành công.\n"<<Mau::RESET; ghiFile(); }
        } catch(const LoiHeThong& e){ cout<<Mau::DO<<"  [LỖI] "<<e.what()<<Mau::RESET<<"\n"; }
    }
}

// ------------------------------- MENU GIA SƯ --------------------------------
void QuanLyHeThong::menuGiaSu(GiaSu& gs){
    while(true){
        cout<<Mau::TIM<<"\n===== MENU GIA SƯ ("<<gs.getHoTen()<<") =====\n"<<Mau::RESET;
        cout<<Mau::MENU<<"  1. Tạo/cập nhật hồ sơ (FR06)\n  2. Đăng ký nhận lớp (FR07)\n  3. Xem yêu cầu đang mở\n"
            <<"  4. Bảng xếp hạng gia sư\n  5. Xem lớp học hiện tại\n  6. Đổi mật khẩu (FR02)\n  0. Đăng xuất\n"<<Mau::RESET;
        int c=nhapSo("  Chọn: ");
        try{
            if(c==0){ ghiFile(); break; }
            else if(c==1){ string mon=chonMon("  Chọn môn dạy:"); string td=nhapDong("  Trình độ: ");
                           gs.taoHoSo(mon,td); cout<<Mau::XANHLA<<"  -> Đã tạo hồ sơ (chờ Admin duyệt).\n"<<Mau::RESET; ghiFile(); }
            else if(c==2){ YeuCauTimGiaSu* yc=chonYeuCauMo(&gs); if(yc){ gs.dangKyNhanLop(yc->getMaYeuCau()); ghiFile(); } }
            else if(c==3){ int d=0; for(const auto& yc: dsYeuCau) if(!daCoHopDong(yc->getMaYeuCau())){ yc->printInfo(cout); cout<<"\n"; d++; }
                           if(d==0) cout<<Mau::VANG<<"  (không có yêu cầu đang mở)\n"<<Mau::RESET; }
            else if(c==4) xemBXH();
            else if(c==5) xemLopHocHienTai(gs.getMaNguoiDung(), VaiTro::GIA_SU);
            else if(c==6){ string cu=nhapDong("  Mật khẩu hiện tại: "); string moi=nhapDong("  Mật khẩu mới: ");
                           gs.doiMatKhau(cu,moi); cout<<Mau::XANHLA<<"  -> Đổi mật khẩu thành công.\n"<<Mau::RESET; ghiFile(); }
        } catch(const LoiHeThong& e){ cout<<Mau::DO<<"  [LỖI] "<<e.what()<<Mau::RESET<<"\n"; }
    }
}

// ---- Vòng lặp chính: Đăng nhập / Đăng ký -> nd->hienThiMenu() (ĐA HÌNH) ----
void QuanLyHeThong::chay(){
    seedOnFirstRun();
    while(true){
        cout<<Mau::CYAN<<"\n========== HỆ THỐNG KẾT NỐI GIA SƯ ==========\n"<<Mau::RESET;
        cout<<Mau::MENU<<"  1. Đăng nhập\n  2. Đăng ký tài khoản mới (Phụ huynh / Gia sư)\n  0. Thoát\n"<<Mau::RESET;
        int chon=nhapSo("  Chọn: ");
        if(chon==0) break;
        if(chon==2){
            try{ dangKyTaiKhoanMoi(); }
            catch(const LoiHeThong& e){ cout<<Mau::DO<<"  [LỖI] "<<e.what()<<Mau::RESET<<"\n"; }
            continue;
        }
        string u=nhapDong("  Tên đăng nhập: ");
        string p=nhapDong("  Mật khẩu     : ");
        try{
            NguoiDung* nd=dangNhap(u,p);                       // FR01
            cout<<Mau::XANHLA<<"  Đăng nhập thành công! Vai trò: "<<vaiTroStr(nd->vaiTro())<<"\n"<<Mau::RESET;
            nd->hienThiMenu();   // <<< ĐA HÌNH: dispatch đúng menu theo kiểu thật của lớp con
        } catch(const LoiHeThong& e){
            cout<<Mau::DO<<"  [LỖI ĐĂNG NHẬP] "<<e.what()<<Mau::RESET<<"\n";
        }
    }
    ghiFile();
}

int main(){
    system("chcp 65001 > nul"); 
    QuanLyHeThong ht;
    ht.chay();
    return 0;
}



















