// ildg_to_topcharge.cpp
//
// Converts a CL2QCD ILDG/LIME gauge configuration into the flat binary
// format consumed by meas_topcharge_su3 in the Topological-freezing-in-SU2-3
// project (single ASCII header line + volume*4*18 native-endian doubles,
// row-major Re/Im interleaved, site index ((t*L+x)*L+y)*L+z, mu order t,x,y,z).
//
// Also verifies the converted field by computing the average plaquette and
// comparing against the <plaquette> value stored in the ILDG XML record.

#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

static constexpr uint32_t LIME_MAGIC = 0x456789abu;

// ---------- byte swap ----------
static inline uint32_t bswap32(uint32_t x) {
    return ((x & 0xFF000000u) >> 24) | ((x & 0x00FF0000u) >> 8) |
           ((x & 0x0000FF00u) << 8)  | ((x & 0x000000FFu) << 24);
}
static inline uint64_t bswap64(uint64_t x) {
    return ((x & 0xFF00000000000000ull) >> 56) |
           ((x & 0x00FF000000000000ull) >> 40) |
           ((x & 0x0000FF0000000000ull) >> 24) |
           ((x & 0x000000FF00000000ull) >> 8)  |
           ((x & 0x00000000FF000000ull) << 8)  |
           ((x & 0x0000000000FF0000ull) << 24) |
           ((x & 0x000000000000FF00ull) << 40) |
           ((x & 0x00000000000000FFull) << 56);
}
static inline bool host_is_little_endian() {
    uint16_t v = 1;
    return *reinterpret_cast<uint8_t*>(&v) == 1;
}
static inline double be_bytes_to_double(const uint8_t* b) {
    uint64_t raw;
    std::memcpy(&raw, b, 8);
    if (host_is_little_endian()) raw = bswap64(raw);
    double d;
    std::memcpy(&d, &raw, 8);
    return d;
}
static inline float be_bytes_to_float(const uint8_t* b) {
    uint32_t raw;
    std::memcpy(&raw, b, 4);
    if (host_is_little_endian()) raw = bswap32(raw);
    float f;
    std::memcpy(&f, &raw, 4);
    return f;
}

// ---------- LIME parsing ----------
struct LimeRecord {
    std::string type;
    long data_offset;
    uint64_t data_length;
};

static std::vector<LimeRecord> scan_lime(std::FILE* f) {
    std::vector<LimeRecord> out;
    std::fseek(f, 0, SEEK_END);
    long file_size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    while (std::ftell(f) < file_size) {
        uint8_t header[144];
        if (std::fread(header, 1, 144, f) != 144) break;
        uint32_t magic;
        std::memcpy(&magic, header, 4);
        if (host_is_little_endian()) magic = bswap32(magic);
        if (magic != LIME_MAGIC) {
            std::cerr << "LIME magic mismatch at offset " << std::ftell(f) - 144 << "\n";
            std::exit(1);
        }
        uint64_t data_len;
        std::memcpy(&data_len, header + 8, 8);
        if (host_is_little_endian()) data_len = bswap64(data_len);
        char type_buf[129];
        std::memcpy(type_buf, header + 16, 128);
        type_buf[128] = '\0';
        LimeRecord r;
        r.type = std::string(type_buf);
        r.data_offset = std::ftell(f);
        r.data_length = data_len;
        out.push_back(r);
        // records are padded to 8-byte boundary
        uint64_t padded = (data_len + 7) & ~uint64_t(7);
        std::fseek(f, padded, SEEK_CUR);
    }
    return out;
}

// ---------- minimal XML tag extraction ----------
static std::string extract_tag(const std::string& xml, const std::string& tag) {
    std::string open = "<" + tag + ">";
    std::string close = "</" + tag + ">";
    auto a = xml.find(open);
    if (a == std::string::npos) return {};
    a += open.size();
    auto b = xml.find(close, a);
    if (b == std::string::npos) return {};
    std::string s = xml.substr(a, b - a);
    // trim whitespace
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.erase(s.begin());
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
    return s;
}

// ---------- plaquette ----------
static inline long long user_link_index(int t, int x, int y, int z, int mu,
                                        int /*T*/, int L) {
    long long site = ((long long)t * L + x) * L + y;
    site = site * L + z;
    return (site * 4 + mu) * 18;
}

static inline void su3_mul(const double* A, const double* B, double* C) {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            double re = 0.0, im = 0.0;
            for (int k = 0; k < 3; ++k) {
                double ar = A[2 * (i * 3 + k)];
                double ai = A[2 * (i * 3 + k) + 1];
                double br = B[2 * (k * 3 + j)];
                double bi = B[2 * (k * 3 + j) + 1];
                re += ar * br - ai * bi;
                im += ar * bi + ai * br;
            }
            C[2 * (i * 3 + j)] = re;
            C[2 * (i * 3 + j) + 1] = im;
        }
}

static inline void su3_mul_dag(const double* A, const double* B, double* C) {
    // C = A * B^dag
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            double re = 0.0, im = 0.0;
            for (int k = 0; k < 3; ++k) {
                double ar = A[2 * (i * 3 + k)];
                double ai = A[2 * (i * 3 + k) + 1];
                double br =  B[2 * (j * 3 + k)];
                double bi = -B[2 * (j * 3 + k) + 1];
                re += ar * br - ai * bi;
                im += ar * bi + ai * br;
            }
            C[2 * (i * 3 + j)] = re;
            C[2 * (i * 3 + j) + 1] = im;
        }
}

static inline double su3_re_trace(const double* A) {
    return A[0] + A[8] + A[16];
}

static inline int wrap(int c, int n) { return (c % n + n) % n; }

static double average_plaquette(const double* gf, int T, int L) {
    long long nplaq = 0;
    double sum = 0.0;
    for (int t = 0; t < T; ++t)
    for (int x = 0; x < L; ++x)
    for (int y = 0; y < L; ++y)
    for (int z = 0; z < L; ++z) {
        int c[4] = {t, x, y, z};
        int n[4] = {T, L, L, L};
        for (int mu = 0; mu < 4; ++mu)
            for (int nu = mu + 1; nu < 4; ++nu) {
                int cpm[4] = {c[0], c[1], c[2], c[3]};
                int cpn[4] = {c[0], c[1], c[2], c[3]};
                cpm[mu] = wrap(c[mu] + 1, n[mu]);
                cpn[nu] = wrap(c[nu] + 1, n[nu]);
                const double* U_mu    = gf + user_link_index(c[0], c[1], c[2], c[3], mu, T, L);
                const double* U_nu_pm = gf + user_link_index(cpm[0], cpm[1], cpm[2], cpm[3], nu, T, L);
                const double* U_mu_pn = gf + user_link_index(cpn[0], cpn[1], cpn[2], cpn[3], mu, T, L);
                const double* U_nu    = gf + user_link_index(c[0], c[1], c[2], c[3], nu, T, L);
                double tmp1[18], tmp2[18], tmp3[18];
                su3_mul(U_mu, U_nu_pm, tmp1);
                su3_mul_dag(tmp1, U_mu_pn, tmp2);
                su3_mul_dag(tmp2, U_nu, tmp3);
                sum += su3_re_trace(tmp3);
                ++nplaq;
            }
    }
    return sum / (3.0 * nplaq);
}

// ---------- main ----------
int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0]
                  << " INPUT.ildg OUTPUT.conf [--header 'text'] [--no-check]\n"
                  << "  Lattice dimensions are read from the <ildg-format> XML record.\n";
        return 1;
    }
    const char* in_path  = argv[1];
    const char* out_path = argv[2];
    std::string header_line = "# converted from CL2QCD ILDG";
    bool do_check = true;
    for (int i = 3; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--header" && i + 1 < argc) { header_line = argv[++i]; }
        else if (a == "--no-check") { do_check = false; }
        else { std::cerr << "Unknown arg: " << a << "\n"; return 1; }
    }

    std::FILE* f = std::fopen(in_path, "rb");
    if (!f) { std::perror(in_path); return 1; }
    auto records = scan_lime(f);

    std::string ildg_format_xml;
    std::string ildg_metadata_xml;
    const LimeRecord* binary = nullptr;
    for (const auto& r : records) {
        if (r.type.find("ildg-format") != std::string::npos) {
            ildg_format_xml.resize(r.data_length);
            std::fseek(f, r.data_offset, SEEK_SET);
            std::fread(&ildg_format_xml[0], 1, r.data_length, f);
        } else if (r.type.find("ildg-binary-data") != std::string::npos) {
            binary = &r;
        } else if (r.type.find("scidac-private-file-xml") != std::string::npos ||
                   r.type.find("scidac-file-xml") != std::string::npos ||
                   r.type.find("xlf-info") != std::string::npos ||
                   r.type.find("plaquette") != std::string::npos ||
                   r.type.find("ildg-data-lfn") != std::string::npos) {
            std::string s(r.data_length, '\0');
            std::fseek(f, r.data_offset, SEEK_SET);
            std::fread(&s[0], 1, r.data_length, f);
            ildg_metadata_xml += s;
            ildg_metadata_xml += "\n";
        }
    }
    if (ildg_format_xml.empty() || !binary) {
        std::cerr << "Missing ildg-format or ildg-binary-data record.\n";
        return 1;
    }

    // precision & dims
    std::string precision_s = extract_tag(ildg_format_xml, "precision");
    std::string lx = extract_tag(ildg_format_xml, "lx");
    std::string ly = extract_tag(ildg_format_xml, "ly");
    std::string lz = extract_tag(ildg_format_xml, "lz");
    std::string lt = extract_tag(ildg_format_xml, "lt");
    int precision = std::stoi(precision_s);  // 32 or 64
    int Lx = std::stoi(lx), Ly = std::stoi(ly), Lz = std::stoi(lz), Lt = std::stoi(lt);
    if (Lx != Ly || Ly != Lz) {
        std::cerr << "Expected cubic spatial volume, got "
                  << Lx << "x" << Ly << "x" << Lz << "\n";
        return 1;
    }
    int L = Lx, T = Lt;
    long long volume = (long long)T * L * L * L;
    std::cerr << "ILDG header: T=" << T << " L=" << L
              << " precision=" << precision << "\n";

    // size check
    long long expected_bytes =
        volume * 4 * 18 * (precision == 32 ? 4 : 8);
    if ((long long)binary->data_length != expected_bytes) {
        std::cerr << "binary payload size " << binary->data_length
                  << " != expected " << expected_bytes << "\n";
        return 1;
    }

    // read payload
    std::vector<uint8_t> raw(binary->data_length);
    std::fseek(f, binary->data_offset, SEEK_SET);
    if (std::fread(raw.data(), 1, binary->data_length, f) != binary->data_length) {
        std::cerr << "short read on payload\n"; return 1;
    }
    std::fclose(f);

    // allocate user field
    std::vector<double> gf(volume * 4 * 18);

    // ILDG traversal: for t in [0,T) for z for y for x for mu_ildg in [0,4)
    //   16 bytes per complex * 9 complex = 144 bytes/link at double precision
    const int bytes_per_real = (precision == 32 ? 4 : 8);
    const int bytes_per_link = 2 * 9 * bytes_per_real;
    for (int t = 0; t < T; ++t)
    for (int z = 0; z < L; ++z)
    for (int y = 0; y < L; ++y)
    for (int x = 0; x < L; ++x)
    for (int mu_i = 0; mu_i < 4; ++mu_i) {
        long long ildg_linear =
            (((long long)t * L + z) * L + y) * L + x;
        long long off = (ildg_linear * 4 + mu_i) * bytes_per_link;
        int mu_u = (mu_i + 1) % 4;  // ildg (x,y,z,t) -> user (t,x,y,z)
        long long dst = user_link_index(t, x, y, z, mu_u, T, L);
        for (int k = 0; k < 18; ++k) {
            const uint8_t* p = raw.data() + off + k * bytes_per_real;
            gf[dst + k] = (precision == 32) ? (double)be_bytes_to_float(p)
                                            : be_bytes_to_double(p);
        }
    }

    // self-check: plaquette
    if (do_check) {
        double p_ildg = -1.0;
        std::string meta = ildg_metadata_xml;
        // CL2QCD writes plaquette in xlf-info and/or as a LIME record named "plaquette"
        std::string pv = extract_tag(meta, "plaquette");
        if (pv.empty()) {
            // xlf-info style: "plaq = 0.xxxx"
            auto pos = meta.find("plaq");
            if (pos != std::string::npos) {
                auto eq = meta.find('=', pos);
                if (eq != std::string::npos) {
                    pv = meta.substr(eq + 1, 32);
                }
            }
        }
        if (!pv.empty()) { try { p_ildg = std::stod(pv); } catch (...) {} }
        double p_ours = average_plaquette(gf.data(), T, L);
        std::cerr << "plaquette: ours=" << p_ours
                  << " ildg=" << (p_ildg < 0 ? "n/a" : std::to_string(p_ildg))
                  << "\n";
        if (p_ildg > 0 && std::fabs(p_ours - p_ildg) > 1e-8) {
            std::cerr << "WARNING: plaquette mismatch (|diff|="
                      << std::fabs(p_ours - p_ildg)
                      << "). Axis/mu mapping may be wrong.\n";
        }
    }

    // write output
    std::FILE* out = std::fopen(out_path, "wb");
    if (!out) { std::perror(out_path); return 1; }
    std::fprintf(out, "%s\n", header_line.c_str());
    if (std::fwrite(gf.data(), sizeof(double), gf.size(), out) != gf.size()) {
        std::cerr << "write failed\n"; return 1;
    }
    std::fclose(out);
    std::cerr << "Wrote " << out_path << " ("
              << gf.size() * sizeof(double) << " bytes payload)\n";
    return 0;
}
