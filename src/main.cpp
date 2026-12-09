#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/UndoObject.hpp>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <unordered_set>
#include <cctype>
#include <functional>
#include <Geode/cocos/touch_dispatcher/CCTouchDispatcher.h>

using namespace geode::prelude;

namespace {
struct JideStyle {
    char const* name;
    char const* family;
    char const* description;
    ccColor3B main;
    ccColor3B detail;
    ccColor3B accent;
    int motif; // 0 orbital, 1 angular, 2 organic, 3 grid, 4 crystalline, 5 minimal
};

constexpr JideStyle STYLES[] = {
    {"COSMOS", "ATMOSPHERIC", "Orbital rings, distant particles and soft light", {34, 39, 93}, {91, 104, 196}, {164, 184, 255}, 0},
    {"VOIDLINE", "DARK / MINIMAL", "Thin framing, broken lines and sparse accents", {25, 29, 42}, {88, 98, 119}, {183, 199, 222}, 5},
    {"CIRCUIT", "TECH / MECHANICAL", "Layered rails, nodes and precise geometry", {20, 66, 75}, {44, 153, 166}, {121, 239, 222}, 3},
    {"FRACTURE", "ANGULAR / CONTRAST", "Sharp shards, offset edges and hard highlights", {83, 29, 62}, {186, 55, 107}, {255, 142, 183}, 1},
    {"AURORA", "SOFT / LUMINOUS", "Flowing accents and scattered light points", {25, 76, 69}, {70, 165, 133}, {165, 255, 214}, 2},
    {"ANTARCTIC", "CRYSTALLINE", "Cold facets, ice-cut framing and polar highlights", {31, 76, 112}, {89, 160, 205}, {190, 239, 255}, 4},
    {"AQUAMARINE", "OCEANIC", "Layered sea-glass details and flowing light", {18, 83, 91}, {42, 163, 159}, {143, 244, 224}, 2},
    {"EMBER", "WARM / TEXTURED", "Dense accents, sparks and warm edge lighting", {91, 43, 29}, {187, 87, 47}, {255, 185, 105}, 1},
    {"MONOLITH", "ARCHITECTURAL", "Heavy framing, repeated panels and hard corners", {48, 53, 61}, {118, 128, 139}, {216, 225, 232}, 3},
    {"HALO", "CELESTIAL", "Circular motifs, halos and balanced spacing", {72, 49, 104}, {151, 110, 198}, {229, 203, 255}, 0},
    {"ANNIHILATED", "HIGH CONTRAST", "Fractured shards, hard cuts and aggressive framing", {64, 23, 45}, {168, 43, 91}, {255, 116, 165}, 6},
    {"NINE CIRCLES", "PULSE / NEON", "Repeated rings, pulse nodes and rhythmic lines", {37, 25, 88}, {106, 62, 191}, {218, 164, 255}, 7}
};
constexpr size_t STYLE_COUNT = sizeof(STYLES) / sizeof(STYLES[0]);
size_t g_style = 0;
bool g_ambience = true;
bool g_cameraEnabled = true;
bool g_waterEnabled = true;
size_t g_palette = 0;

bool isValidJideKey(std::string key) {
    std::transform(key.begin(), key.end(), key.begin(),
        [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
    static const std::unordered_set<std::string> valid = {
        "JIDE-FAEY-FL2M-EVPU",
        "JIDE-EKD5-LMBM-KF4T",
        "JIDE-E5BJ-SWZD-5M9J",
        "JIDE-4NNT-TGMB-355E",
        "JIDE-XQ8Q-PKV4-MW36",
        "JIDE-YUT2-WHZB-F4XK",
        "JIDE-278Y-DBXF-X72H",
        "JIDE-VHG7-YXP4-LVPL",
        "JIDE-4P3D-42QC-SJME",
        "JIDE-J3F7-WMQU-5YT7",
        "JIDE-NRBV-454G-8PBM",
        "JIDE-P84D-QDA3-Y77U",
        "JIDE-CNDR-BPK8-VLEY",
        "JIDE-AHRX-EZN3-98HV",
        "JIDE-ZF9D-EJY7-2W36",
        "JIDE-RMAQ-LTR5-BA5E",
        "JIDE-29CX-VC5G-9MFA",
        "JIDE-4WCE-RWYC-6BDE",
        "JIDE-VH88-P9M6-V78R",
        "JIDE-EVJG-5ZHH-MBM3",
        "JIDE-HRDK-74RW-Y3TJ",
        "JIDE-5P2B-6A9X-GQ92",
        "JIDE-U2BQ-DQDS-LL5K",
        "JIDE-JXAU-VNCD-2CKL",
        "JIDE-PNFD-DP7R-8AHY",
        "JIDE-N5Q3-BJXY-RW6Q",
        "JIDE-C4EL-EPBK-Z253",
        "JIDE-CCMR-ZGD3-KDCN",
        "JIDE-XXR2-VUX9-KCGE",
        "JIDE-LQ73-ZQGQ-GX37",
        "JIDE-QJBN-F5CV-VACB",
        "JIDE-EADE-F943-PS5R",
        "JIDE-SYXH-C3YC-L73W",
        "JIDE-GLEM-E8SX-G7CZ",
        "JIDE-AJPQ-VYDM-W8L6",
        "JIDE-WL6M-MWDS-6JHM",
        "JIDE-SRB2-KVDV-3KU5",
        "JIDE-5JFL-6P6K-X85B",
        "JIDE-AM6P-TTA7-G7LL",
        "JIDE-K6CK-TR6R-9LZZ",
        "JIDE-368M-T3G4-9XWG",
        "JIDE-5UUN-L7QV-F6AG",
        "JIDE-JLX8-T7V8-PS6B",
        "JIDE-ULHG-5PSP-RCDE",
        "JIDE-297G-PF49-ZGJV",
        "JIDE-2EU9-NVG5-LVTT",
        "JIDE-DK7N-4BSJ-8QEZ",
        "JIDE-FCQW-XZ4D-XW32",
        "JIDE-YVVL-99MN-JFX6",
        "JIDE-X3ET-N644-HUMV",
        "JIDE-23QL-NDHF-EKAK",
        "JIDE-2PNK-4KF3-XB8D",
        "JIDE-KS6N-27TR-U3AZ",
        "JIDE-2UJ6-3MPS-EMNK",
        "JIDE-Q8CR-Z2S7-NETR",
        "JIDE-KBQK-J7WL-QCBQ",
        "JIDE-WKEM-VWNZ-UA76",
        "JIDE-KMAY-TH39-PGP7",
        "JIDE-2TTJ-WKB8-EE29",
        "JIDE-6UXC-SRSS-3CW5",
        "JIDE-9PRR-JWWT-8LTE",
        "JIDE-B2PS-A46N-MT59",
        "JIDE-LXWL-JHQF-NN7Y",
        "JIDE-5XBL-KNN6-852U",
        "JIDE-N6RN-J4HM-4D28",
        "JIDE-TH5B-GCLV-A2MQ",
        "JIDE-UMH3-WMTV-TCB3",
        "JIDE-LZGL-NES6-HCUS",
        "JIDE-DL4U-HZ9G-AE6B",
        "JIDE-H8F8-DNDD-4P87",
        "JIDE-PKGJ-785K-2EDH",
        "JIDE-RMG9-Q9BT-Z5SN",
        "JIDE-CAAD-F9SA-J8KR",
        "JIDE-AHLD-E7ZP-RDZ3",
        "JIDE-TSZK-3AU4-QRTE",
        "JIDE-7A3T-GZ3F-DXML",
        "JIDE-NY9K-WBXA-3P8Q",
        "JIDE-49Q4-WZBA-HNBC",
        "JIDE-YAZT-FMCG-7PDY",
        "JIDE-PENV-MJH8-Q7GB",
        "JIDE-AKYY-Y9CJ-ETXL",
        "JIDE-J3HP-8VLJ-ZYJT",
        "JIDE-T4XA-GGM6-KNF9",
        "JIDE-6LKK-GJ99-XJCE",
        "JIDE-5HZP-4RDG-DVKH",
        "JIDE-5ZBG-GK7B-M6XV",
        "JIDE-Z7XX-6RHG-QYNZ",
        "JIDE-J4SJ-D2DT-N9RQ",
        "JIDE-S84V-VT67-HUWU",
        "JIDE-JA75-UWAD-2E8T",
        "JIDE-RFKG-BLZ2-V93B",
        "JIDE-FKHT-AEPF-LAV6",
        "JIDE-PW85-2QYA-ZE97",
        "JIDE-RMKG-2Z8U-GGY4",
        "JIDE-V88B-VBLC-MRFG",
        "JIDE-HTZC-YUD7-FWC2",
        "JIDE-C2PA-48KK-8ABT",
        "JIDE-PFT8-FWS8-7MKA",
        "JIDE-W3K6-7R2Q-J4UC",
        "JIDE-9SWQ-NFRE-JFUM",
        "JIDE-GS7M-JQ3K-RV4B",
        "JIDE-8HRP-A9T5-BV9D",
        "JIDE-R2EQ-4EUY-KK3K",
        "JIDE-HXGF-RFCS-YLXS",
        "JIDE-JDJZ-PL6V-6GHY",
        "JIDE-AMJL-WUUF-R294",
        "JIDE-LA2C-LB55-CYVK",
        "JIDE-BKMT-UEX4-F8DP",
        "JIDE-RSXL-KSQH-P6L8",
        "JIDE-S27W-X28S-7B2M",
        "JIDE-JZ8B-JQUM-8YWH",
        "JIDE-2N75-X8QV-R67C",
        "JIDE-UCLL-9QCV-4XVB",
        "JIDE-8PS6-TAJE-44R4",
        "JIDE-RQHG-K8DN-FNTV",
        "JIDE-DU4V-HB3R-X8A6",
        "JIDE-A7DB-632N-X4RG",
        "JIDE-DR5E-2FW7-EW6K",
        "JIDE-T3CS-MWNW-BHX7",
        "JIDE-6C6C-LVX4-58VM",
        "JIDE-WTQZ-95KR-7KAE",
        "JIDE-SHAU-45XX-HTZ4",
        "JIDE-WZDC-8UHN-MZ2R",
        "JIDE-HAFJ-TLKA-SYYQ",
        "JIDE-YS4J-ZD2E-NDC3",
        "JIDE-HNW8-LSR5-429A",
        "JIDE-2UAP-QH8P-BMVY",
        "JIDE-A4EN-BSQ4-DBFJ",
        "JIDE-AHWN-5LR8-DUVZ",
        "JIDE-2UHY-YHDX-7BXF",
        "JIDE-Q29L-MQ5Q-BXJA",
        "JIDE-MM5G-5H65-A4J5",
        "JIDE-VBQ7-QGPB-HYSX",
        "JIDE-WBYD-WTDM-FG7E",
        "JIDE-2UYG-626F-HTJR",
        "JIDE-CQHK-9C89-YLHL",
        "JIDE-2PGB-T672-EVPA",
        "JIDE-KHV4-JDW6-93WK",
        "JIDE-ACZU-EK34-USQZ",
        "JIDE-XEG3-DFHX-KYK7",
        "JIDE-F57K-FQYP-8JL5",
        "JIDE-AV7P-B99V-VVVX",
        "JIDE-AKFM-YDPC-2RVH",
        "JIDE-NCKQ-J3A3-3FR9",
        "JIDE-BGPT-XJRW-3W86",
        "JIDE-NZZN-9TUV-M2KQ",
        "JIDE-ZJB9-6NYL-CEBK",
        "JIDE-7CVS-8M8B-QXGL",
        "JIDE-TUKA-4P4X-KRKX",
        "JIDE-49AX-4XFG-59RD",
        "JIDE-VPNF-V9XG-DKW8",
        "JIDE-C5FE-29TG-RPUT",
        "JIDE-TK9F-9EZ8-EETS",
        "JIDE-7KCH-ULFQ-KP9Z",
        "JIDE-56EG-BLVA-CDTE",
        "JIDE-Q45V-TSWT-R6DU",
        "JIDE-ABBN-BR7X-F4SP",
        "JIDE-D4D3-4J42-VC96",
        "JIDE-FWKC-QTHC-GMTS",
        "JIDE-3TS6-PV5Z-KJ77",
        "JIDE-YAET-KHXT-5GZR",
        "JIDE-677B-8KG9-BP8K",
        "JIDE-MEVN-EUMQ-FUDW",
        "JIDE-RA7X-XBGG-JFPT",
        "JIDE-M7F6-MM49-YKBN",
        "JIDE-J4CZ-B29Y-EHKS",
        "JIDE-YBF8-7WNA-9YLY",
        "JIDE-S645-G34Q-4KL5",
        "JIDE-D2F7-MZJN-V594",
        "JIDE-6DNT-TD6D-A7G9",
        "JIDE-TQWL-BKQ7-NR3S",
        "JIDE-VSGF-7ADW-4END",
        "JIDE-RXWH-4HY6-4ZSM",
        "JIDE-QSNM-874G-HCJH",
        "JIDE-62W5-GQA4-P7LR",
        "JIDE-R84X-54FC-7DMB",
        "JIDE-7Z6L-JUY5-PWB9",
        "JIDE-Y23D-6ME3-3AA8",
        "JIDE-Q2AA-299N-LYHQ",
        "JIDE-E6UT-85GM-CTA6",
        "JIDE-SSDP-XXXR-BCFS",
        "JIDE-DXME-BYF9-TVXF",
        "JIDE-XCTT-NHFL-GUJ2",
        "JIDE-MYCG-F73G-KT4R",
        "JIDE-GBWZ-7TR8-686H",
        "JIDE-QW5M-CEG2-CRR2",
        "JIDE-S8HS-XSSZ-SYMR",
        "JIDE-7KGE-234L-BNTM",
        "JIDE-UL3A-5ENH-SUE7",
        "JIDE-KKQB-35XA-9ERA",
        "JIDE-DM25-BN5S-YSCC",
        "JIDE-AZWY-RSJ4-4VLZ",
        "JIDE-TG6C-BVUQ-BT7Y",
        "JIDE-9N43-FYN7-4X8T",
        "JIDE-YYPE-CYPM-3KFA",
        "JIDE-54DH-KVVL-R45R",
        "JIDE-G9MK-ALUM-KBFT",
        "JIDE-VYSC-LQFU-MY8N",
        "JIDE-EWUN-4SEU-DPL5",
        "JIDE-SC6M-F87P-Y8SM",
        "JIDE-2875-YEE6-6LR3",
        "JIDE-BN6P-S2XG-9VRN",
        "JIDE-CRPN-NXBH-AA3S",
        "JIDE-55E6-NFHD-X424",
        "JIDE-9VVJ-EDX8-XU4H",
        "JIDE-8LEB-NZ83-U4JM",
        "JIDE-ZLBB-N8MN-F7JT",
        "JIDE-ZWW5-7JG3-5BCR",
        "JIDE-Q4P5-4L4B-DRQ6",
        "JIDE-ZPS8-J7J7-5ZRP",
        "JIDE-3SZE-227A-TXWB",
        "JIDE-S6J8-RDMT-4QZW",
        "JIDE-GHLB-HQV6-LNP2",
        "JIDE-GU3H-6DN3-32A8",
        "JIDE-7V2G-2RXJ-S3BG",
        "JIDE-FH7C-W2LV-ZARV",
        "JIDE-QFFD-7TF3-2P4P",
        "JIDE-SC5E-GD8B-TYQL",
        "JIDE-LTUZ-N9HJ-CUZL",
        "JIDE-V4CZ-DGPC-78Y8",
        "JIDE-SHFG-MC82-AAYG",
        "JIDE-RULG-DUJ6-HVA4",
        "JIDE-3CNL-F45G-SNAE",
        "JIDE-K2EC-3R4R-KAY6",
        "JIDE-FDW3-7FVG-5XC6",
        "JIDE-EEQH-HMED-A69F",
        "JIDE-UL7J-HVBD-4D4V",
        "JIDE-CMEN-RBAN-BYNK",
        "JIDE-VQX3-LC6A-CHEK",
        "JIDE-WEAG-SPK8-DFNM",
        "JIDE-MCSP-E64E-UB6E",
        "JIDE-YJZP-RZJB-WQ9V",
        "JIDE-HT6Q-7LQ9-QWKW",
        "JIDE-P6NM-L5NC-DH9L",
        "JIDE-JK3N-XP25-MVE3",
        "JIDE-X8US-JEZN-FHDB",
        "JIDE-46AJ-4G7U-6WMD",
        "JIDE-ZMS7-ZG7M-NR2B",
        "JIDE-2R9V-6HPM-PC9U",
        "JIDE-PDQ8-MZQK-HBRR",
        "JIDE-HVXS-YNE4-TAVE",
        "JIDE-UWGL-2B7T-E9AE",
        "JIDE-2TGP-JM4T-39Z3",
        "JIDE-RSBD-M3YH-7465",
        "JIDE-N5LY-H2G3-SXV8",
        "JIDE-WVBA-8246-7VKZ",
        "JIDE-NLTF-Y7F6-QQQK",
        "JIDE-LR3L-CQA6-PC5L",
        "JIDE-JZNW-GR6R-K223",
        "JIDE-H8HK-QMBC-7AJE"
    };
    return valid.contains(key);
}

std::string num(float v) {
    auto s = fmt::format("{:.2f}", v);
    while (s.size() && s.back() == '0') s.pop_back();
    if (s.size() && s.back() == '.') s.pop_back();
    return s == "-0" ? "0" : s;
}
struct Deco {
    int id;
    float x, y, rot, sx, sy;
    int z;
    std::string extra;
};
void push(std::vector<Deco>& out, int id, float x, float y, float rot=0.f, float sx=1.f, float sy=1.f, int z=0, std::string extra="") {
    out.push_back({id,x,y,rot,sx,sy,z,extra});
}
std::string serialize(std::vector<Deco> const& items) {
    std::string s;
    for (auto const& d : items) {
        int editorLayer = d.z >= 6 ? 4 : (d.z >= 5 ? 3 : (d.z >= 3 ? 2 : 1));
        s += fmt::format("1,{},2,{},3,{},6,{},20,{},24,{},128,{},129,{}{};",
            d.id, num(d.x), num(d.y), num(d.rot), editorLayer, d.z, num(d.sx), num(d.sy), d.extra);
    }
    return s;
}

// Each family has a different construction grammar; this is geometry placement,
// not a palette-only tint operation.

std::vector<Deco> buildDecoration(CCArray* selected, JideStyle const& st) {
    std::vector<Deco> out;
    if (!selected || selected->count() == 0) return out;

    float minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;
    unsigned validCount = 0;
    for (auto raw : CCArrayExt<GameObject*>(selected)) {
        if (!raw || raw->m_isTrigger) continue; // Accept EDL-built decoration structures too.
        auto r = raw->getObjectRect();
        auto p = raw->getPosition();
        float l = r.size.width > 0.f ? r.origin.x : p.x - 15.f;
        float b = r.size.height > 0.f ? r.origin.y : p.y - 15.f;
        float rr = r.size.width > 0.f ? r.origin.x + r.size.width : p.x + 15.f;
        float t = r.size.height > 0.f ? r.origin.y + r.size.height : p.y + 15.f;
        minX = std::min(minX, l); minY = std::min(minY, b);
        maxX = std::max(maxX, rr); maxY = std::max(maxY, t);
        ++validCount;
    }
    if (!validCount) return out;

    // Build a coarse occupancy map from the actual selected object positions.
    // This lets the generated frame follow concave / stepped EDL structures
    // instead of treating every selection as one large rectangle.
    std::unordered_set<unsigned long long> occupied;
    for (auto raw : CCArrayExt<GameObject*>(selected)) {
        if (!raw || raw->m_isTrigger) continue;
        auto p = raw->getPosition();
        auto gx = static_cast<int>(std::lround(p.x / 30.f));
        auto gy = static_cast<int>(std::lround(p.y / 30.f));
        unsigned long long key = (static_cast<unsigned long long>(static_cast<unsigned int>(gx)) << 32) | static_cast<unsigned int>(gy);
        occupied.insert(key);
    }
    auto hasCell = [&occupied](int x, int y) {
        unsigned long long key = (static_cast<unsigned long long>(static_cast<unsigned int>(x)) << 32) | static_cast<unsigned int>(y);
        return occupied.find(key) != occupied.end();
    };
    unsigned edgeCount = 0;
    for (auto raw : CCArrayExt<GameObject*>(selected)) {
        if (!raw || raw->m_isTrigger || edgeCount >= 320) continue;
        auto p = raw->getPosition();
        int gx = static_cast<int>(std::lround(p.x / 30.f));
        int gy = static_cast<int>(std::lround(p.y / 30.f));
        constexpr float cell = 30.f;
        // Use the actual matching outline pieces: horizontal caps and vertical pillars.
        if (!hasCell(gx, gy + 1)) { push(out, 468, p.x, p.y + cell*.5f, 0.f, 1.f, 1.f, 2); ++edgeCount; }
        if (!hasCell(gx, gy - 1) && edgeCount < 320) { push(out, 468, p.x, p.y - cell*.5f, 180.f, 1.f, 1.f, 2); ++edgeCount; }
        if (!hasCell(gx + 1, gy) && edgeCount < 320) { push(out, 471, p.x + cell*.5f, p.y, 90.f, 1.f, 1.f, 2); ++edgeCount; }
        if (!hasCell(gx - 1, gy) && edgeCount < 320) { push(out, 471, p.x - cell*.5f, p.y, 270.f, 1.f, 1.f, 2); ++edgeCount; }
    }

    // One coherent, hand-authored composition around the selection bounds.
    // Object IDs are regular GD decoration objects, not arbitrary gameplay blocks.
    float pad = 18.f;
    float left = minX - pad, right = maxX + pad;
    float bottom = minY - pad, top = maxY + pad;
    float width = std::max(30.f, right-left);
    float height = std::max(30.f, top-bottom);
    float cx = (left+right)*.5f, cy = (bottom+top)*.5f;
    float scale = std::clamp(std::min(width,height)/120.f, .55f, 1.65f);

    // Thin perimeter rails with deliberate corner anchors.
    int railSegments = std::clamp(static_cast<int>(std::ceil(width/60.f)), 1, 8);
    for (int i=0; i<railSegments; ++i) {
        float x = left + (i+.5f)*width/railSegments;
        push(out, 468, x, top, 0.f, std::max(.7f,width/railSegments/30.f), .72f, 1);
        push(out, 468, x, bottom, 180.f, std::max(.7f,width/railSegments/30.f), .72f, 1);
    }
    int sideSegments = std::clamp(static_cast<int>(std::ceil(height/60.f)), 1, 6);
    for (int i=0; i<sideSegments; ++i) {
        float y = bottom + (i+.5f)*height/sideSegments;
        push(out, 468, right, y, 90.f, .72f, std::max(.7f,height/sideSegments/30.f), 1);
        push(out, 468, left, y, 270.f, .72f, std::max(.7f,height/sideSegments/30.f), 1);
    }

    // Discrete spike accents are decorative objects, not collision hazards.
    // They sit just outside the selected footprint and are separated to avoid clutter.
    int spikeCount = std::clamp(static_cast<int>(width / 150.f), 2, 6);
    for (int i = 0; i < spikeCount; ++i) {
        float x = left + width * (i + 1.f) / (spikeCount + 1.f);
        int spikeID = (i % 2 == 0) ? 20 : 21;
        push(out, spikeID, x, bottom - 9.f * scale, 0.f, .62f * scale, .62f * scale, 3);
    }

    // Four corner anchors and a controlled rhythm of small highlights.
    int anchor = st.motif==4 ? 229 : (st.motif==3 ? 85 : 236);
    float anchorScale = .62f*scale;
    push(out, anchor, left, top, 0.f, anchorScale, anchorScale, 3);
    push(out, anchor, right, top, 90.f, anchorScale, anchorScale, 3);
    push(out, anchor, right, bottom, 180.f, anchorScale, anchorScale, 3);
    push(out, anchor, left, bottom, 270.f, anchorScale, anchorScale, 3);

    int nodes = std::clamp(static_cast<int>(width/72.f), 1, 7);
    for (int i=1; i<=nodes; ++i) {
        float x = left + width * i / (nodes+1);
        push(out, (i%2) ? 50 : 51, x, top, 0.f, .42f*scale, .42f*scale, 4);
        push(out, 1887, x, bottom, 0.f, .30f*scale, .30f*scale, 4);
    }

    // A distinct decorative grammar for each visual family.
    switch (st.motif) {
        case 0: // COSMOS / HALO — orbital rings and satellites
            push(out, 236, cx, top+15.f*scale, 0.f, .72f*scale, .72f*scale, 3);
            push(out, 405, cx, bottom-14.f*scale, 0.f, .58f*scale, .58f*scale, 3);
            push(out, 1888, left-7.f*scale, cy, 0.f, .48f*scale, .48f*scale, 4);
            push(out, 1888, right+7.f*scale, cy, 0.f, .48f*scale, .48f*scale, 4);
            break;
        case 1: // FRACTURE / EMBER — blades and thorn clusters
            push(out, 18, left+width*.25f, top+14.f*scale, 0.f, .55f*scale, .55f*scale, 3);
            push(out, 19, cx, top+17.f*scale, 0.f, .62f*scale, .62f*scale, 3);
            push(out, 20, right-width*.25f, top+14.f*scale, 0.f, .55f*scale, .55f*scale, 3);
            push(out, 185, cx, bottom-14.f*scale, 90.f, .60f*scale, .60f*scale, 3);
            break;
        case 2: // AURORA / AQUAMARINE — flowing waves and soft lights
            push(out, 157, cx, top+12.f*scale, 0.f, std::max(.8f,width/90.f), .70f*scale, 2);
            push(out, 129, left-10.f*scale, cy+height*.18f, 0.f, .52f*scale, .52f*scale, 2);
            push(out, 130, right+10.f*scale, cy+height*.18f, 0.f, .52f*scale, .52f*scale, 2);
            push(out, 1887, cx, bottom-12.f*scale, 0.f, .45f*scale, .45f*scale, 4);
            break;
        case 3: // CIRCUIT / MONOLITH — pipes, connectors and hardware
            push(out, 237, cx, top+13.f*scale, 0.f, std::max(.8f,width/90.f), .62f*scale, 3);
            push(out, 238, left, cy, 0.f, .62f*scale, .62f*scale, 3);
            push(out, 238, right, cy, 90.f, .62f*scale, .62f*scale, 3);
            push(out, 87, cx, bottom-14.f*scale, 0.f, .62f*scale, .62f*scale, 3);
            break;
        case 4: // GLACIER — crystalline pipes and ice facets
            push(out, 231, cx, top+13.f*scale, 0.f, .78f*scale, .78f*scale, 3);
            push(out, 177, left-10.f*scale, cy, 90.f, .62f*scale, .62f*scale, 3);
            push(out, 178, right+10.f*scale, cy, 270.f, .62f*scale, .62f*scale, 3);
            push(out, 179, cx, bottom-13.f*scale, 0.f, .70f*scale, .70f*scale, 3);
            break;
        case 6: // ANNIHILATED — broken shard clusters and hard-cut accents
            for (int i = 0; i < 5; ++i) {
                float t = (i + 1.f) / 6.f;
                float x = left + width * t;
                float y = (i % 2 == 0) ? top + 18.f * scale : bottom - 18.f * scale;
                push(out, (i % 2 == 0) ? 18 : 19, x, y, (i % 2 == 0) ? 18.f : 162.f, .58f * scale, .72f * scale, 4);
                push(out, 20, x + (i % 2 == 0 ? 9.f : -9.f) * scale, y + (i % 2 == 0 ? 10.f : -10.f) * scale, 0.f, .32f * scale, .32f * scale, 5);
            }
            push(out, 85, left, cy, 0.f, .5f * scale, .5f * scale, 4);
            push(out, 85, right, cy, 180.f, .5f * scale, .5f * scale, 4);
            break;
        case 7: // NINE CIRCLES — a measured row of repeated ring motifs
            for (int i = 0; i < 9; ++i) {
                float x = left + width * (i + .5f) / 9.f;
                float y = (i % 2 == 0) ? top + 15.f * scale : bottom - 15.f * scale;
                float sz = (i % 3 == 0) ? .58f : .40f;
                push(out, (i % 2 == 0) ? 50 : 51, x, y, 0.f, sz * scale, sz * scale, 4);
                push(out, 1887, x, cy, 0.f, .24f * scale, .24f * scale, 5);
            }
            push(out, 236, cx, cy, 0.f, .7f * scale, .7f * scale, 3);
            break;
        default: // VOIDLINE — restrained outline and pin-light details
            push(out, 467, cx, cy, 0.f, std::max(.8f,width/30.f), std::max(.8f,height/30.f), 0);
            push(out, 50, cx, top+10.f*scale, 0.f, .35f*scale, .35f*scale, 4);
            push(out, 50, cx, bottom-10.f*scale, 0.f, .35f*scale, .35f*scale, 4);
            break;
    }
    if (g_ambience) {
        int particles = std::clamp(static_cast<int>(width / 34.f), 4, 18);
        for (int i = 0; i < particles; ++i) {
            float t = (i + 1.f) / (particles + 1.f);
            float x = left + width * t;
            float y = (i % 2 == 0) ? top + 27.f * scale : bottom - 25.f * scale;
            float size = (i % 3 == 0) ? .34f : .22f;
            push(out, (i % 2 == 0) ? 1887 : 1888, x, y, (i * 37) % 360, size * scale, size * scale, 5);
        }
        push(out, 50, left - 12.f * scale, cy + height * .28f, 0.f, .28f * scale, .28f * scale, 5);
        push(out, 50, right + 12.f * scale, cy - height * .28f, 0.f, .28f * scale, .28f * scale, 5);
    }

    if (g_cameraEnabled) {
        // Native 2.2 camera triggers: zoom cue at the entrance and restore at exit.
        push(out, 1913, left, cy, 0.f, 1.f, 1.f, 6,
            ",10,0.35,371,1.12");
        push(out, 1916, cx, cy, 0.f, 1.f, 1.f, 6,
            ",10,0.45,28,0,29,-12");
        push(out, 1913, right, cy, 0.f, 1.f, 1.f, 6,
            ",10,0.35,371,1.0");
    }

    if (g_waterEnabled) {
        // Waterline dressing: alternating water tiles and bubbles beneath the
        // selected section, plus a native Shock Wave trigger as the drop cue.
        int waterTiles = std::clamp(static_cast<int>(width / 30.f), 3, 24);
        for (int i = 0; i < waterTiles; ++i) {
            float x = left + (i + .5f) * width / waterTiles;
            push(out, (i % 2) ? 419 : 420, x, bottom - 30.f * scale, 0.f,
                std::max(.55f, width / waterTiles / 30.f), .72f * scale, 5);
        }
        for (int i = 0; i < std::min(12, waterTiles); ++i) {
            float x = left + (i + .5f) * width / std::min(12, waterTiles);
            float y = bottom - (48.f + (i % 3) * 13.f) * scale;
            push(out, (i % 2) ? 50 : 51, x, y, 0.f, .20f * scale, .20f * scale, 5);
        }
        push(out, 2905, cx, bottom - 30.f * scale, 0.f, 1.f, 1.f, 6,
            ",175,0.8,176,0.28,180,0.5,179,0.7,181,0.12,182,0.45,177,0,512,0.9");
    }
    return out;
}

CCLabelBMFont* label(char const* text, float scale, ccColor3B color) {
    auto l = CCLabelBMFont::create(text, "bigFont.fnt");
    if (l) { l->setScale(scale); l->setColor(color); }
    return l;
}
void addText(CCNode* n, char const* s, float x, float y, float scale, ccColor3B c) {
    if (auto l=label(s,scale,c)) { l->setAnchorPoint({0.f,.5f}); l->setPosition({x,y}); n->addChild(l); }
}
}

class JideToggleDragDelegate : public CCObject, public CCTargetedTouchDelegate {
public:
    std::function<bool(CCTouch*, CCEvent*)> began;
    std::function<void(CCTouch*, CCEvent*)> moved;
    std::function<void(CCTouch*, CCEvent*)> ended;
    std::function<void(CCTouch*, CCEvent*)> cancelled;

    static JideToggleDragDelegate* create() {
        auto ret = new JideToggleDragDelegate();
        if (ret) { ret->autorelease(); return ret; }
        return nullptr;
    }
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        return began ? began(touch, event) : false;
    }
    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        if (moved) moved(touch, event);
    }
    void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
        if (ended) ended(touch, event);
    }
    void ccTouchCancelled(CCTouch* touch, CCEvent* event) override {
        if (cancelled) cancelled(touch, event);
    }
};

class $modify(JideEditorUI, EditorUI) {
    struct Fields : TextInputDelegate {
        std::string enteredKey;
        float panelScale = 1.f;
        void textChanged(CCTextInputNode* node) override {
            enteredKey = node ? node->getString() : "";
        }

        CCLayerColor* panel = nullptr;
        CCMenu* controls = nullptr;
        CCMenu* decorOptions = nullptr;
        CCMenu* cameraOptions = nullptr;
        CCMenu* effectsOptions = nullptr;
        CCMenu* tabMenu = nullptr;
        int activeTab = 0;
        CCArray* previewObjects = nullptr;
        CCArray* sourceSelection = nullptr;
        CCMenuItemSpriteExtra* previewButton = nullptr;
        CCMenuItemSpriteExtra* cancelButton = nullptr;
        CCMenuItemSpriteExtra* confirmButton = nullptr;
        CCMenu* toggleMenu = nullptr;
        JideToggleDragDelegate* dragListener = nullptr;
        bool draggingToggle = false;
        bool movedToggle = false;
        CCPoint toggleTouchOffset = {0,0};
        CCPoint toggleTouchStart = {0,0};
        CCLabelBMFont* styleName = nullptr;
        CCLabelBMFont* family = nullptr;
        CCLabelBMFont* description = nullptr;
        CCDrawNode* preview = nullptr;
        CCLayerColor* accessPanel = nullptr;
        CCTextInputNode* keyInput = nullptr;
    };

    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto toggle = CCMenu::create();
        auto circle = CCDrawNode::create();
        // CCDrawNode does not infer its bounds from drawDot/drawSegment.
        // Without an explicit size the menu item has a zero-sized hitbox.
        circle->setContentSize({44.f, 44.f});
        circle->drawDot({22,22},20,{.035f,.075f,.105f,.98f});
        circle->drawDot({22,22},17,{.07f,.15f,.19f,.98f});
        circle->drawSegment({22,7},{22,37},1.5f,{.25f,.85f,.78f,1.f});
        circle->drawSegment({7,22},{37,22},1.5f,{.25f,.85f,.78f,1.f});
        auto glyph = label("J", .82f, {205,255,246});
        if (glyph) { glyph->setPosition({22,22}); circle->addChild(glyph,2); }
        auto item = CCMenuItemSpriteExtra::create(circle,this,menu_selector(JideEditorUI::onToggle));
        item->setID("jide-toggle"_spr);
        item->setPosition({22.f,22.f});
        toggle->addChild(item);
        toggle->setContentSize({44.f,44.f});
        toggle->setAnchorPoint({0.f,0.f});
        float defaultToggleX = win.width - 58.f;
        float defaultToggleY = win.height * .52f - 22.f;
        float savedToggleX = Mod::get()->getSavedValue<float>("toggle-x", defaultToggleX);
        float savedToggleY = Mod::get()->getSavedValue<float>("toggle-y", defaultToggleY);
        savedToggleX = std::clamp(savedToggleX, 0.f, win.width - 44.f);
        savedToggleY = std::clamp(savedToggleY, 0.f, win.height - 44.f);
        toggle->setPosition({savedToggleX, savedToggleY});
        addChild(toggle,1200);
        m_fields->toggleMenu = toggle;

        // A short tap opens the studio; dragging repositions the floating J
        // button and stores its location for the next editor session.
        auto dragListener = JideToggleDragDelegate::create();
        dragListener->began = [this](CCTouch* touch, CCEvent*) {
            if (!m_fields->toggleMenu || !m_fields->toggleMenu->isVisible()) return false;
            auto local = m_fields->toggleMenu->convertToNodeSpace(touch->getLocation());
            if (!CCRect(0,0,44,44).containsPoint(local)) return false;
            auto inParent = this->convertToNodeSpace(touch->getLocation());
            m_fields->draggingToggle = true;
            m_fields->movedToggle = false;
            m_fields->toggleTouchStart = inParent;
            m_fields->toggleTouchOffset = ccpSub(m_fields->toggleMenu->getPosition(), inParent);
            return true;
        };
        dragListener->moved = [this, win](CCTouch* touch, CCEvent*) {
            if (!m_fields->draggingToggle || !m_fields->toggleMenu) return;
            auto inParent = this->convertToNodeSpace(touch->getLocation());
            if (ccpDistance(inParent, m_fields->toggleTouchStart) > 7.f) m_fields->movedToggle = true;
            auto pos = ccpAdd(inParent, m_fields->toggleTouchOffset);
            pos.x = std::clamp(pos.x, 0.f, win.width - 44.f);
            pos.y = std::clamp(pos.y, 0.f, win.height - 44.f);
            m_fields->toggleMenu->setPosition(pos);
        };
        dragListener->ended = [this](CCTouch*, CCEvent*) {
            if (!m_fields->draggingToggle) return;
            m_fields->draggingToggle = false;
            auto pos = m_fields->toggleMenu->getPosition();
            Mod::get()->setSavedValue("toggle-x", pos.x);
            Mod::get()->setSavedValue("toggle-y", pos.y);
            if (!m_fields->movedToggle) onToggle(nullptr);
        };
        dragListener->cancelled = [this](CCTouch*, CCEvent*) {
            m_fields->draggingToggle = false;
        };
        m_fields->dragListener = dragListener;
        CCTouchDispatcher::get()->addTargetedDelegate(dragListener, -500, true);

        constexpr float W=360.f, H=320.f;
        auto panel=CCLayerColor::create({8,13,23,250},W,H);
        panel->setContentSize({W,H});
        float uiScale = std::min({1.f, (win.width-24.f)/W, (win.height-24.f)/H});
        panel->setScale(uiScale);
        panel->setCascadeOpacityEnabled(true);
        m_fields->panelScale = uiScale;
        panel->setPosition({std::max(12.f,win.width-W*uiScale-68.f),(win.height-H*uiScale)*.5f});
        panel->setID("jide-studio-panel"_spr);
        addChild(panel,1190);
        m_fields->panel=panel;

        auto top=CCLayerColor::create({50,203,185,255},W,3.f);
        top->setPosition({0,H-3}); panel->addChild(top);
        auto side=CCLayerColor::create({23,61,72,255},3.f,H);
        panel->addChild(side);
        auto header=CCLayerColor::create({13,23,34,255},W-3.f,54.f);
        header->setPosition({3,H-57.f}); panel->addChild(header);
        addText(panel,"JIDE",18,292,.58f,{232,250,248});
        addText(panel,"DECORATION STUDIO",88,292,.30f,{111,221,207});
        addText(panel,"OFFLINE GENERATOR  /  10 BUILT-IN STYLES",18,270,.22f,{111,137,157});

        auto section=CCLayerColor::create({13,22,33,255},W-32.f,82.f);
        section->setPosition({16,200}); panel->addChild(section);
        auto accent=CCLayerColor::create({35,179,164,255},3.f,54.f);
        accent->setPosition({16,214}); panel->addChild(accent);
        m_fields->styleName=label(STYLES[g_style].name,.76f,{245,249,255});
        if(m_fields->styleName){m_fields->styleName->setAnchorPoint({0,0.5f});m_fields->styleName->setPosition({29,256});panel->addChild(m_fields->styleName);}
        m_fields->family=label(STYLES[g_style].family,.27f,{101,220,204});
        if(m_fields->family){m_fields->family->setAnchorPoint({0,0.5f});m_fields->family->setPosition({29,232});panel->addChild(m_fields->family);}
        m_fields->description=label(STYLES[g_style].description,.235f,{172,188,203});
        if(m_fields->description){m_fields->description->setAnchorPoint({0,0.5f});m_fields->description->setPosition({29,211});panel->addChild(m_fields->description);}
        addText(panel,"LIVE STYLE PREVIEW",18,186,.23f,{111,221,207});

        auto preview=CCDrawNode::create();
        preview->drawRect(CCRect(0,0,296,62), {.035f,.065f,.095f,.95f}, 1.f, {.12f,.25f,.31f,.8f});
        preview->drawSegment({16,31},{280,31},1.4f,{.20f,.30f,.38f,1});
        preview->drawSegment({30,17},{30,45},1.2f,{.22f,.45f,.48f,1});
        preview->drawSegment({266,17},{266,45},1.2f,{.22f,.45f,.48f,1});
        preview->drawDot({30,31},5,{.2f,.75f,.72f,1});
        preview->drawDot({266,31},5,{.2f,.75f,.72f,1});
        preview->setPosition({32,116});
        panel->addChild(preview);
        addText(panel,"GENERATION OPTIONS",18,96,.21f,{132,157,174});
        m_fields->preview=preview;
        refresh();

        auto menu=CCMenu::create();
        auto prev=CCMenuItemSpriteExtra::create(label("<",.65f,{205,224,234}),this,menu_selector(JideEditorUI::onPrev));
        auto next=CCMenuItemSpriteExtra::create(label(">",.65f,{205,224,234}),this,menu_selector(JideEditorUI::onNext));
        auto previewButton=CCMenuItemSpriteExtra::create(
            ButtonSprite::create("PREVIEW DECOR",132,0,.58f,true,"goldFont.fnt","GJ_button_01.png",26.f),
            this,menu_selector(JideEditorUI::onPreview)
        );
        auto cancelButton=CCMenuItemSpriteExtra::create(
            ButtonSprite::create("CANCEL",92,0,.58f,true,"goldFont.fnt","GJ_button_06.png",26.f),
            this,menu_selector(JideEditorUI::onCancelPreview)
        );
        auto confirmButton=CCMenuItemSpriteExtra::create(
            ButtonSprite::create("APPLY",92,0,.58f,true,"goldFont.fnt","GJ_button_01.png",26.f),
            this,menu_selector(JideEditorUI::onConfirmPreview)
        );
        prev->setPosition({34,24}); next->setPosition({W-34,24});
        previewButton->setPosition({W*.5f,24});
        cancelButton->setPosition({W*.5f-54,24});
        confirmButton->setPosition({W*.5f+54,24});
        menu->addChild(prev); menu->addChild(next);
        menu->addChild(previewButton); menu->addChild(cancelButton); menu->addChild(confirmButton);
        menu->setContentSize({W,H});
        menu->setAnchorPoint({0.f,0.f});
        menu->setPosition({0.f,0.f});
        panel->addChild(menu,20);
        m_fields->controls=menu;
        m_fields->previewButton=previewButton;
        m_fields->cancelButton=cancelButton;
        m_fields->confirmButton=confirmButton;
        cancelButton->setVisible(false); confirmButton->setVisible(false);

        // Separate functional pages keep the studio compact instead of stacking
        // every generation control into one crowded row.
        auto decorOptions = CCMenu::create();
        auto cameraOptions = CCMenu::create();
        auto effectsOptions = CCMenu::create();
        auto ambienceButton=CCMenuItemSpriteExtra::create(
            ButtonSprite::create(g_ambience ? "AMBIENCE ON" : "AMBIENCE OFF",104,0,.48f,true,"goldFont.fnt","GJ_button_01.png",22.f),
            this,menu_selector(JideEditorUI::onToggleAmbience)
        );
        auto paletteButton=CCMenuItemSpriteExtra::create(
            ButtonSprite::create("PALETTE 1",92,0,.48f,true,"goldFont.fnt","GJ_button_01.png",22.f),
            this,menu_selector(JideEditorUI::onNextPalette)
        );
        ambienceButton->setPosition({W*.5f-58,56});
        paletteButton->setPosition({W*.5f+58,56});
        decorOptions->addChild(ambienceButton);
        decorOptions->addChild(paletteButton);

        auto cameraButton=CCMenuItemSpriteExtra::create(
            ButtonSprite::create(g_cameraEnabled ? "CAMERA ON" : "CAMERA OFF",112,0,.48f,true,"goldFont.fnt","GJ_button_01.png",22.f),
            this,menu_selector(JideEditorUI::onToggleCamera)
        );
        cameraButton->setPosition({W*.5f,56});
        cameraOptions->addChild(cameraButton);

        auto waterButton=CCMenuItemSpriteExtra::create(
            ButtonSprite::create(g_waterEnabled ? "WATER FX ON" : "WATER FX OFF",112,0,.48f,true,"goldFont.fnt","GJ_button_01.png",22.f),
            this,menu_selector(JideEditorUI::onToggleWater)
        );
        waterButton->setPosition({W*.5f,56});
        effectsOptions->addChild(waterButton);

        for (auto options : {decorOptions,cameraOptions,effectsOptions}) {
            options->setContentSize({W,H});
            options->setAnchorPoint({0.f,0.f});
            options->setPosition({0.f,0.f});
            panel->addChild(options,21);
        }
        m_fields->decorOptions=decorOptions;
        m_fields->cameraOptions=cameraOptions;
        m_fields->effectsOptions=effectsOptions;

        auto tabs=CCMenu::create();
        const char* tabNames[]={"DECOR","CAMERA","EFFECTS"};
        SEL_MenuHandler tabCallbacks[]={menu_selector(JideEditorUI::onTabDecor),menu_selector(JideEditorUI::onTabCamera),menu_selector(JideEditorUI::onTabEffects)};
        float tabX[]={74.f,180.f,286.f};
        for(int i=0;i<3;i++){
            auto tab=CCMenuItemSpriteExtra::create(
                ButtonSprite::create(tabNames[i],88,0,.48f,true,"goldFont.fnt",i==0?"GJ_button_01.png":"GJ_button_05.png",22.f),
                this,tabCallbacks[i]
            );
            tab->setPosition({tabX[i],104});
            tabs->addChild(tab);
        }
        tabs->setContentSize({W,H});
        tabs->setAnchorPoint({0.f,0.f});
        tabs->setPosition({0.f,0.f});
        panel->addChild(tabs,22);
        m_fields->tabMenu=tabs;
        m_fields->decorOptions->setVisible(true);
        m_fields->cameraOptions->setVisible(false);
        m_fields->effectsOptions->setVisible(false);
        m_fields->activeTab=0;


        auto access = CCLayerColor::create({7,12,21,255},W,H);
        panel->addChild(access,30);
        m_fields->accessPanel = access;
        addText(access,"JIDE / ACCESS",22,278,.56f,{235,250,248});
        addText(access,"Enter one of your activation keys to unlock the studio.",22,250,.235f,{145,169,185});
        auto keyInput = CCTextInputNode::create(310,34,"JIDE-XXXX-XXXX-XXXX","bigFont.fnt");
        keyInput->setPosition({W*.5f,197});
        keyInput->setString(Mod::get()->getSavedValue<std::string>("activation-key",""));
        keyInput->setDelegate(m_fields.self());
        m_fields->enteredKey = keyInput->getString();
        auto inputBack = CCLayerColor::create({17,31,43,255},310.f,38.f);
        inputBack->setPosition({25.f,178.f});
        access->addChild(inputBack,0);
        access->addChild(keyInput,1);
        m_fields->keyInput = keyInput;
        auto activateMenu = CCMenu::create();
        auto activateButton = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("UNLOCK JIDE",142,0,.68f,true,"goldFont.fnt","GJ_button_01.png",24.f),
            this,menu_selector(JideEditorUI::onActivate));
        activateButton->setPosition({W*.5f,138});
        activateMenu->addChild(activateButton);
        activateMenu->setPosition({0,0});
        access->addChild(activateMenu);
        addText(access,"Offline key check  /  no account or network required",22,85,.20f,{104,132,151});
        bool unlocked = isValidJideKey(Mod::get()->getSavedValue<std::string>("activation-key",""));
        Mod::get()->setSavedValue("activated",unlocked);
        access->setVisible(!unlocked);

        panel->setVisible(false); menu->setVisible(false);
        return true;
    }


    void onExit() override {
        if (m_fields->dragListener) {
            CCTouchDispatcher::get()->removeDelegate(m_fields->dragListener);
            m_fields->dragListener = nullptr;
        }
        EditorUI::onExit();
    }

    void refresh() {
        auto const& s=STYLES[g_style];
        if(m_fields->styleName)m_fields->styleName->setString(s.name);
        if(m_fields->family)m_fields->family->setString(s.family);
        if(m_fields->description)m_fields->description->setString(s.description);
        auto d=m_fields->preview;
        if(!d) return;
        d->clear();
        d->drawRect(CCRect(0,0,296,62),{.025f,.045f,.070f,.98f},1.f,{.13f,.24f,.30f,.9f});
        auto color=[](ccColor3B c){return ccc4f(c.r/255.f,c.g/255.f,c.b/255.f,1.f);};
        auto a=color(s.main), b=color(s.detail), hi=color(s.accent);
        d->drawSegment({16,12},{280,12},1.6f,b);
        d->drawSegment({16,50},{280,50},1.6f,b);
        d->drawSegment({16,12},{16,50},1.6f,b);
        d->drawSegment({280,12},{280,50},1.6f,b);
        d->drawDot({16,12},3.5f,hi); d->drawDot({280,12},3.5f,hi);
        d->drawDot({16,50},3.5f,hi); d->drawDot({280,50},3.5f,hi);
        d->drawSegment({38,31},{258,31},1.f,a);
        if(s.motif==0) {
            for(int i=0;i<8;i++){float t=i*0.785398f; CCPoint p1={148+13*std::cos(t),31+13*std::sin(t)}; CCPoint p2={148+19*std::cos(t+.35f),31+19*std::sin(t+.35f)}; d->drawSegment(p1,p2,2.f,hi);}
            d->drawDot({148,31},5.f,b); d->drawDot({95,31},3.f,hi); d->drawDot({201,31},3.f,hi);
        } else if(s.motif==1) {
            CCPoint p[4]={{126,19},{140,43},{154,19},{168,43}};
            d->drawSegment(p[0],p[1],2.2f,hi); d->drawSegment(p[1],p[2],2.2f,hi); d->drawSegment(p[2],p[3],2.2f,hi);
            d->drawDot({72,31},3.f,b); d->drawDot({224,31},3.f,b);
        } else if(s.motif==2) {
            for(int i=0;i<9;i++){float x=52+i*24.f; float y=31+8*std::sin(i*.8f); if(i) {float px=52+(i-1)*24.f; float py=31+8*std::sin((i-1)*.8f); d->drawSegment({px,py},{x,y},2.f,hi);}}
            d->drawDot({48,31},4.f,b); d->drawDot({248,31},4.f,b);
        } else if(s.motif==3) {
            for(int i=0;i<5;i++){float x=76+i*36.f; d->drawSegment({x,20},{x,42},1.5f,b); d->drawDot({x,31},3.2f,hi);}
            d->drawSegment({76,20},{220,20},1.4f,hi); d->drawSegment({76,42},{220,42},1.4f,hi);
        } else if(s.motif==4) {
            CCPoint p[4]={{148,45},{160,31},{148,17},{136,31}};
            d->drawPolygon(p,4,hi,.8f,b);
            d->drawSegment({76,20},{88,42},1.8f,hi); d->drawSegment({220,20},{208,42},1.8f,hi);
            d->drawDot({148,31},3.f,a);
        } else if(s.motif==6) {
            for(int i=0;i<5;i++){float x=66+i*40.f; float y=(i%2)?42.f:20.f; d->drawSegment({x-10,y-9},{x+10,31},2.f,hi); d->drawSegment({x+10,31},{x+18,y+8},1.6f,b);}
            d->drawSegment({52,16},{244,46},.8f,b); d->drawSegment({52,46},{244,16},.8f,b);
        } else if(s.motif==7) {
            for(int i=0;i<9;i++){float x=48+i*25.f; d->drawDot({x,31},(i%3==0)?7.f:5.f,b); d->drawDot({x,31},2.4f,hi);}
            d->drawSegment({38,31},{258,31},.9f,hi);
        } else {
            d->drawSegment({56,20},{240,20},1.f,hi);
            d->drawSegment({56,42},{240,42},1.f,hi);
            d->drawDot({148,31},4.f,hi);
        }
    }

    void setPanelOpen(bool show) {
        auto panel = m_fields->panel;
        if (!panel) return;
        bool unlocked = isValidJideKey(Mod::get()->getSavedValue<std::string>("activation-key",""));
        m_fields->accessPanel->setVisible(show && !unlocked);
        m_fields->controls->setVisible(show && unlocked);
        panel->stopAllActions();
        if (show) {
            panel->setVisible(true);
            panel->setScale(m_fields->panelScale * .92f);
            panel->setOpacity(0);
            panel->runAction(CCSpawn::create(
                CCEaseBackOut::create(CCScaleTo::create(.24f,m_fields->panelScale)),
                CCFadeTo::create(.19f,250),
                nullptr
            ));
        } else {
            panel->runAction(CCSequence::create(
                CCSpawn::create(
                    CCEaseBackIn::create(CCScaleTo::create(.16f,m_fields->panelScale*.92f)),
                    CCFadeTo::create(.14f,0),
                    nullptr
                ),
                CCCallFunc::create(this,callfunc_selector(JideEditorUI::finishPanelClose)),
                nullptr
            ));
        }
    }

    void finishPanelClose() {
        if (!m_fields->panel) return;
        m_fields->panel->setVisible(false);
        m_fields->panel->setOpacity(250);
        m_fields->panel->setScale(m_fields->panelScale);
    }

    void onToggle(CCObject*) {
        setPanelOpen(!m_fields->panel->isVisible());
    }

    void onActivate(CCObject*) {
        auto key = m_fields->keyInput ? m_fields->keyInput->getString() : m_fields->enteredKey;
        if (!isValidJideKey(key)) {
            FLAlertLayer::create("Jide","This key is not valid. Use one of the supplied JIDE keys.","OK")->show();
            return;
        }
        Mod::get()->setSavedValue("activation-key",key);
        Mod::get()->setSavedValue("activated",true);
        m_fields->accessPanel->setVisible(false);
        m_fields->controls->setVisible(m_fields->panel->isVisible());
        FLAlertLayer::create("Jide","Access granted. Jide Decoration Studio is unlocked.","OK")->show();
    }
    void animateStyleChange() {
        refresh();
        if (m_fields->preview) {
            m_fields->preview->stopAllActions();
            m_fields->preview->setScale(.94f);
            m_fields->preview->runAction(CCEaseBackOut::create(CCScaleTo::create(.2f,1.f)));
        }
        if (m_fields->styleName) {
            m_fields->styleName->stopAllActions();
            m_fields->styleName->setOpacity(80);
            m_fields->styleName->runAction(CCFadeTo::create(.18f,255));
        }
    }
    void onPrev(CCObject*) {g_style=(g_style+STYLE_COUNT-1)%STYLE_COUNT;animateStyleChange();}
    void onNext(CCObject*) {g_style=(g_style+1)%STYLE_COUNT;animateStyleChange();}

    void setActiveTab(int tab) {
        m_fields->activeTab = std::clamp(tab,0,2);
        if(m_fields->decorOptions)m_fields->decorOptions->setVisible(m_fields->activeTab==0);
        if(m_fields->cameraOptions)m_fields->cameraOptions->setVisible(m_fields->activeTab==1);
        if(m_fields->effectsOptions)m_fields->effectsOptions->setVisible(m_fields->activeTab==2);
        if(m_fields->tabMenu) {
            auto children=m_fields->tabMenu->getChildren();
            if(children) {
                int i=0;
                for(auto child : CCArrayExt<CCNode*>(children)) {
                    if(auto item=typeinfo_cast<CCMenuItemSpriteExtra*>(child)) {
                        auto sprite=typeinfo_cast<ButtonSprite*>(item->getNormalImage());
                        if(sprite) sprite->setColor(i==m_fields->activeTab ? ccColor3B{120,245,222} : ccColor3B{220,230,238});
                    }
                    ++i;
                }
            }
        }
    }
    void onTabDecor(CCObject*) { setActiveTab(0); }
    void onTabCamera(CCObject*) { setActiveTab(1); }
    void onTabEffects(CCObject*) { setActiveTab(2); }

    void onToggleAmbience(CCObject* sender) {
        g_ambience = !g_ambience;
        if (auto item = typeinfo_cast<CCMenuItemSpriteExtra*>(sender)) {
            item->setNormalImage(ButtonSprite::create(g_ambience ? "AMBIENCE ON" : "AMBIENCE OFF",104,0,.48f,true,"goldFont.fnt","GJ_button_01.png",22.f));
        }
        if (m_fields->previewObjects && m_fields->previewObjects->count()) onCancelPreview(nullptr);
    }

    void onNextPalette(CCObject* sender) {
        g_palette = (g_palette + 1) % 4;
        static char const* names[] = {"PALETTE 1","PALETTE 2","PALETTE 3","PALETTE 4"};
        if (auto item = typeinfo_cast<CCMenuItemSpriteExtra*>(sender)) {
            item->setNormalImage(ButtonSprite::create(names[g_palette],92,0,.48f,true,"goldFont.fnt","GJ_button_01.png",22.f));
        }
        if (m_fields->previewObjects && m_fields->previewObjects->count()) onCancelPreview(nullptr);
    }
    void onToggleCamera(CCObject* sender) {
        g_cameraEnabled = !g_cameraEnabled;
        if (auto item = typeinfo_cast<CCMenuItemSpriteExtra*>(sender)) {
            item->setNormalImage(ButtonSprite::create(g_cameraEnabled ? "CAMERA ON" : "CAMERA OFF",92,0,.43f,true,"goldFont.fnt","GJ_button_01.png",22.f));
        }
        if (m_fields->previewObjects && m_fields->previewObjects->count()) onCancelPreview(nullptr);
    }
    void onToggleWater(CCObject* sender) {
        g_waterEnabled = !g_waterEnabled;
        if (auto item = typeinfo_cast<CCMenuItemSpriteExtra*>(sender)) {
            item->setNormalImage(ButtonSprite::create(g_waterEnabled ? "WATER FX ON" : "WATER FX OFF",92,0,.43f,true,"goldFont.fnt","GJ_button_01.png",22.f));
        }
        if (m_fields->previewObjects && m_fields->previewObjects->count()) onCancelPreview(nullptr);
    }

    void onPreview(CCObject*) {
        if (!isValidJideKey(Mod::get()->getSavedValue<std::string>("activation-key",""))) {
            m_fields->accessPanel->setVisible(true);
            m_fields->controls->setVisible(false);
            return;
        }
        if (m_fields->previewObjects && m_fields->previewObjects->count()) onCancelPreview(nullptr);
        auto selected = getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("Jide","Select the structure you want to decorate first.","OK")->show();
            return;
        }
        m_fields->sourceSelection = CCArray::createWithArray(selected);
        auto editor = LevelEditorLayer::get();
        if (!editor) return;
        auto items = buildDecoration(m_fields->sourceSelection, STYLES[g_style]);
        if (items.empty()) {
            FLAlertLayer::create("Jide","No usable structure was found in the selection.","OK")->show();
            return;
        }
        auto before = editor->getAllObjects();
        std::unordered_set<GameObject*> beforeObjects;
        if (before) for (auto obj : CCArrayExt<GameObject*>(before)) if (obj) beforeObjects.insert(obj);
        auto created = editor->createObjectsFromString(serialize(items),true,true);
        if (!created || created->count() == 0) {
            // GD may return an empty array even when it created objects. Diff by
            // pointer identity, not array index: editor objects may be sorted by X.
            auto after = editor->getAllObjects();
            if (after) {
                created = CCArray::create();
                for (auto obj : CCArrayExt<GameObject*>(after))
                    if (obj && !beforeObjects.contains(obj)) created->addObject(obj);
            }
        }
        if (!created || created->count() == 0) {
            FLAlertLayer::create("Jide","GD could not create the preview objects.","OK")->show();
            return;
        }
        m_fields->previewObjects = CCArray::createWithArray(created);
        auto const& st = STYLES[g_style];
        static ccColor3B palettes[4][3] = {
            {{34,39,93},{91,104,196},{164,184,255}},
            {{18,83,91},{42,163,159},{143,244,224}},
            {{91,43,29},{187,87,47},{255,185,105}},
            {{48,53,61},{118,128,139},{216,225,232}}
        };
        auto mainColor = palettes[g_palette][0];
        auto detailColor = palettes[g_palette][1];
        auto glowColor = palettes[g_palette][2];
        for (auto obj : CCArrayExt<GameObject*>(m_fields->previewObjects)) {
            if (!obj || obj->m_isTrigger) continue;
            obj->setObjectColor(mainColor);
            obj->setChildColor(detailColor);
            obj->setGlowColor(glowColor);
            obj->updateObjectEditorColor();
            obj->setOpacity(145);
        }
        deselectAll();
        m_fields->previewButton->setVisible(false);
        m_fields->cancelButton->setVisible(true);
        m_fields->confirmButton->setVisible(true);
        Notification::create("Preview mode — Cancel to remove, Apply to keep",NotificationIcon::Info)->show();
    }

    void onCancelPreview(CCObject*) {
        auto editor = LevelEditorLayer::get();
        if (editor && m_fields->previewObjects) {
            for (auto obj : CCArrayExt<GameObject*>(m_fields->previewObjects)) {
                if (obj) editor->removeObject(obj, false);
            }
        }
        m_fields->previewObjects = nullptr;
        if (m_fields->sourceSelection && m_fields->sourceSelection->count()) {
            deselectAll();
            selectObjects(m_fields->sourceSelection,true);
            updateButtons();
        }
        m_fields->sourceSelection = nullptr;
        if (m_fields->previewButton) m_fields->previewButton->setVisible(true);
        if (m_fields->cancelButton) m_fields->cancelButton->setVisible(false);
        if (m_fields->confirmButton) m_fields->confirmButton->setVisible(false);
    }

    void onConfirmPreview(CCObject*) {
        auto editor = LevelEditorLayer::get();
        if (!editor || !m_fields->previewObjects || !m_fields->previewObjects->count()) return;
        auto kept = CCArray::createWithArray(m_fields->previewObjects);
        editor->addToUndoList(UndoObject::createWithArray(kept,UndoCommand::Paste),false);
        deselectAll();
        selectObjects(kept,true);
        updateButtons();
        Notification::create(fmt::format("{}: applied {} decor pieces",STYLES[g_style].name,kept->count()),NotificationIcon::Success)->show();
        m_fields->previewObjects = nullptr;
        m_fields->sourceSelection = nullptr;
        m_fields->previewButton->setVisible(true);
        m_fields->cancelButton->setVisible(false);
        m_fields->confirmButton->setVisible(false);
        setPanelOpen(false);
    }};


class $modify(JideHelloLayer, MenuLayer) {
    struct Fields {
        CCLayerColor* intro = nullptr;
        CCNode* helloContent = nullptr;
        CCLayerColor* guideContent = nullptr;
    };

    bool init() {
        if (!MenuLayer::init()) return false;
        if (Mod::get()->getSavedValue<bool>("hello-shown", false)) return true;

        auto win = CCDirector::sharedDirector()->getWinSize();
        auto intro = CCLayerColor::create({4,8,15,248},win.width,win.height);
        if (!intro) return true;
        intro->setOpacity(0);
        intro->setCascadeOpacityEnabled(true);
        this->addChild(intro,2000);
        m_fields->intro = intro;

        auto helloGroup = CCNode::create();
        helloGroup->setPosition({0,0});
        intro->addChild(helloGroup);
        m_fields->helloContent = helloGroup;

        auto gem = CCDrawNode::create();
        CCPoint gemPts[]={{0,27},{27,54},{54,27},{27,0}};
        gem->drawPolygon(gemPts,4,{.12f,.72f,.67f,1.f},2.f,{.62f,1.f,.94f,1.f});
        gem->setPosition({win.width*.5f-27.f,win.height*.57f});
        helloGroup->addChild(gem);
        gem->setScale(.7f);
        gem->runAction(CCSequence::create(CCDelayTime::create(.35f),
            CCScaleTo::create(.42f,1.08f),CCScaleTo::create(.28f,1.f),nullptr));

        auto hello=CCLabelBMFont::create("HELLO","bigFont.fnt");
        hello->setPosition({win.width*.5f,win.height*.43f});
        hello->setScale(.72f); hello->setColor({238,255,252});
        helloGroup->addChild(hello);
        auto brand=CCLabelBMFont::create("J I D E","bigFont.fnt");
        brand->setPosition({win.width*.5f,win.height*.36f});
        brand->setScale(.38f); brand->setColor({105,224,205});
        helloGroup->addChild(brand);

        auto guide=CCLayerColor::create({0,0,0,0},win.width,win.height);
        guide->setOpacity(0);
        guide->setCascadeOpacityEnabled(true);
        intro->addChild(guide);
        m_fields->guideContent=guide;
        auto title=CCLabelBMFont::create("QUICK START","bigFont.fnt");
        title->setPosition({win.width*.5f,win.height*.69f});
        title->setScale(.58f); title->setColor({231,250,247}); guide->addChild(title);
        const char* steps[]={
            "01  Open a level in the editor",
            "02  Select the blocks you want to decorate",
            "03  Tap the floating JIDE button",
            "04  Preview a style, then press APPLY"
        };
        for(int i=0;i<4;i++){
            auto line=CCLabelBMFont::create(steps[i],"bigFont.fnt");
            line->setAnchorPoint({.5f,.5f});
            line->setPosition({win.width*.5f,win.height*(.58f-i*.085f)});
            line->setScale(.31f); line->setColor({175,207,215});
            guide->addChild(line);
        }
        auto note=CCLabelBMFont::create("Use UNDO to revert a generated composition","bigFont.fnt");
        note->setPosition({win.width*.5f,win.height*.19f});
        note->setScale(.25f); note->setColor({105,224,205}); guide->addChild(note);

        intro->runAction(CCSequence::create(
            CCFadeTo::create(.32f,255),
            CCDelayTime::create(1.35f),
            CCFadeTo::create(.35f,0),
            CCCallFunc::create(this,callfunc_selector(JideHelloLayer::showGuide)),
            nullptr
        ));
        return true;
    }

    void showGuide() {
        if(!m_fields->intro || !m_fields->guideContent) return;
        m_fields->intro->setOpacity(255);
        m_fields->helloContent->setVisible(false);
        m_fields->guideContent->setOpacity(0);
        m_fields->guideContent->runAction(CCSequence::create(
            CCFadeTo::create(.3f,255),
            CCDelayTime::create(4.2f),
            CCFadeTo::create(.4f,0),
            CCCallFunc::create(this,callfunc_selector(JideHelloLayer::finishIntro)),
            nullptr
        ));
    }

    void finishIntro() {
        if(m_fields->intro) {
            m_fields->intro->removeFromParentAndCleanup(true);
            m_fields->intro=nullptr;
        }
        Mod::get()->setSavedValue("hello-shown",true);
    }
};
