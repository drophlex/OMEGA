// Polaris Sound Lab · online activation: one licence = up to 2 computers at a time (licencias.polarissoundlab.com).
// The licence key itself is still checked offline (RSA). On top of it each computer keeps an activation token from the
// licence server: an RSA signature of "ACT|1|product|email|machine|expiry-day", checked offline here with the public key
// below and renewed in the background when online (30 days each). Without the server (offline, firewall, the server not
// set up yet) a valid key still works for GRACE_DAYS from the first time this computer saw it.
#pragma once
#include <juce_core/juce_core.h>
#include <juce_cryptography/juce_cryptography.h>

namespace psl::act
{
#ifndef PSL_ACT_SERVER
 #define PSL_ACT_SERVER "https://licencias.polarissoundlab.com"
#endif
inline constexpr const char* kServer = PSL_ACT_SERVER;
inline constexpr const char* kActN = "e24a0905d617039093a2c3d509362f4ecca03c78b8c487866daacd67ebc4052074eba32681953b637042f099a622a512467255956d9419cffcb6bf0db5ac734aa689ed694b9f2e7b72268f40c96206e9c3e5226dfd0054b6bc7f7126ac32e6a6632b88e77c2f26ff5595fbfc206e92e793315d623192ae8e3bc5e79f638f50b10e98a1447e545edd86843b4731bc0abd9620b1504c5df3ef19bd0fcb54253ed113a51cf9e9b68568f49323615ef6f8ceb9ffd994ef6cd808e0d24a4ebfd6fb70649c972cdef2e8af4da8e889d2489b87de3d6e75a538e5d098ba335581c9ce59a3a8b10264280a93df2c3f5213a299590ae5752e17d9cc2984ef086fe4826753";
inline constexpr int GRACE_DAYS = 14;
inline constexpr int RENEW_BELOW = 20;   // days left on the token when a background renewal is due

inline int today() { return (int) (juce::Time::currentTimeMillis() / 86400000LL); }

/** a stable, anonymous id of this computer (hashed: the raw ids never leave it) */
inline juce::String machineId()
{
    static const juce::String id = []
    {
        juce::String raw = juce::SystemStats::getUniqueDeviceID();
        if (raw.isEmpty()) raw = juce::SystemStats::getComputerName() + "|" + juce::SystemStats::getLogonName();
        return juce::SHA256 (("PSL|" + raw).toUTF8()).toHexString().substring (0, 32);
    }();
    return id;
}
inline juce::String machineName()
{
    auto n = juce::SystemStats::getComputerName().trim();
    return (n.isEmpty() ? juce::String ("Computer") : n).substring (0, 60);
}

inline bool tokenOk (const juce::String& product, const juce::String& email, const juce::String& token, int exp)
{
    const auto hex = token.retainCharacters ("0123456789abcdefABCDEF");
    if (hex.length() < 64 || exp < today()) return false;
    juce::BigInteger n, s, e (65537);
    n.parseString (kActN, 16); s.parseString (hex, 16);
    if (s >= n) return false;
    const auto msg = "ACT|1|" + product + "|" + email + "|" + machineId() + "|" + juce::String (exp);
    juce::BigInteger m; m.parseString (juce::SHA256 (msg.toUTF8()).toHexString(), 16);
    s.exponentModulo (e, n);
    return s == m;
}

/** this computer may use the licence: a valid token, or the grace period while the server cannot be reached */
inline bool allowed (const juce::XmlElement& x, const juce::String& product, const juce::String& email)
{
    if (! x.hasAttribute ("act")) return true;          // a key from before online activation: until its first check
    if (x.getStringAttribute ("mid") == machineId() && tokenOk (product, email, x.getStringAttribute ("tok"), x.getIntAttribute ("exp")))
        return true;
    const int g = x.getIntAttribute ("grace", 0);
    return g > 0 && x.getStringAttribute ("gmid") == machineId() && today() - g < GRACE_DAYS;
}

enum class Status { ok, badKey, full, offline, refused };
struct Result { Status status = Status::offline; juce::StringArray machines; int used = 0, limit = 2; };

inline juce::var post (const juce::String& path, const juce::var& body, int& httpCode)
{
    httpCode = 0;
    auto url = juce::URL (juce::String (kServer) + path).withPOSTData (juce::JSON::toString (body, true));
    auto opts = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inPostData)
                    .withExtraHeaders ("Content-Type: application/json")
                    .withConnectionTimeoutMs (8000)
                    .withStatusCode (&httpCode);
    if (auto in = url.createInputStream (opts))
        return juce::JSON::parse (in->readEntireStreamAsString());
    return {};
}

/** asks the server for this computer's token and keeps it in x (blocking: call it off the message and audio threads) */
inline Result activateOnline (juce::XmlElement& x, const juce::String& product, const juce::String& email, const juce::String& key)
{
    Result r;
    auto* o = new juce::DynamicObject();
    o->setProperty ("product", product); o->setProperty ("email", email); o->setProperty ("key", key);
    o->setProperty ("machine", machineId()); o->setProperty ("name", machineName());
    int code = 0;
    const auto v = post ("/activate", juce::var (o), code);
    x.setAttribute ("act", 1);
    r.used = (int) v.getProperty ("used", 0); r.limit = (int) v.getProperty ("limit", 2);
    if (code == 200 && (bool) v.getProperty ("ok", false))
    {
        x.setAttribute ("tok", v.getProperty ("token", "").toString());
        x.setAttribute ("exp", (int) v.getProperty ("exp", 0));
        x.setAttribute ("mid", machineId());
        x.removeAttribute ("grace"); x.removeAttribute ("gmid");
        r.status = Status::ok;
    }
    else if (code == 409)
    {
        if (auto* a = v.getProperty ("machines", {}).getArray()) for (auto& m : *a) r.machines.add (m.toString());
        x.removeAttribute ("tok"); x.removeAttribute ("exp"); x.removeAttribute ("grace");
        r.status = Status::full;
    }
    else if (code == 403) { x.removeAttribute ("tok"); x.removeAttribute ("exp"); x.removeAttribute ("grace"); r.status = Status::refused; }
    else
    {
        r.status = Status::offline;                     // no answer: the grace period, from the first time on this computer
        if (x.getIntAttribute ("grace", 0) <= 0 || x.getStringAttribute ("gmid") != machineId())
        { x.setAttribute ("grace", today()); x.setAttribute ("gmid", machineId()); }
    }
    return r;
}

inline bool deactivateOnline (const juce::String& product, const juce::String& email, const juce::String& key)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("product", product); o->setProperty ("email", email); o->setProperty ("key", key); o->setProperty ("machine", machineId());
    int code = 0;
    const auto v = post ("/deactivate", juce::var (o), code);
    return code == 200 && (bool) v.getProperty ("ok", false);
}

/** a token that will run out within RENEW_BELOW days (or none): time to renew in the background */
inline bool renewDue (const juce::XmlElement& x)
{
    return x.getStringAttribute ("mid") != machineId() || x.getIntAttribute ("exp", 0) - today() < RENEW_BELOW;
}

/** the activation messages, English / Spanish */
inline juce::String text (const char* k, bool es)
{
    struct T { const char* k; const char* en; const char* es; };
    static const T t[] = {
        { "wait", "Activating...", "Activando..." },
        { "ok", "Activated on this computer (%u of %l). Thank you for supporting Polaris Sound Lab!", "Activada en esta computadora (%u de %l). \xc2\xa1Gracias por apoyar a Polaris Sound Lab!" },
        { "offline", "Activated. The licence server could not be reached: connect to the internet within 14 days to confirm it.", "Activada. No se pudo contactar al servidor de licencias: con\xc3\xa9" "ctate a internet antes de 14 d\xc3\xad" "as para confirmarla." },
        { "full", "This licence is already active on %l computers (%s). Press DEACTIVATE on one of them, or write to hola@polarissoundlab.com.", "Esta licencia ya est\xc3\xa1 activa en %l computadoras (%s). Presiona DESACTIVAR en una de ellas o escribe a hola@polarissoundlab.com." },
        { "bad", "That key does not match this e-mail. Copy it again, complete.", "Esa llave no corresponde a este correo. C\xc3\xb3piala otra vez completa." },
        { "deact", "DEACTIVATE", "DESACTIVAR" },
        { "deactOk", "Deactivated: this computer's place is free for another one.", "Desactivada: el lugar de esta computadora qued\xc3\xb3 libre para otra." },
        { "deactFail", "Could not reach the licence server. Connect to the internet and try again.", "No se pudo contactar al servidor de licencias. Con\xc3\xa9" "ctate a internet e int\xc3\xa9" "ntalo otra vez." },
    };
    for (auto& e : t) if (juce::String (e.k) == k) return juce::String::fromUTF8 (es ? e.es : e.en);
    return k;
}
inline juce::String resultText (const Result& r, bool es)
{
    switch (r.status)
    {
        case Status::ok: return text ("ok", es).replace ("%u", juce::String (juce::jmax (1, r.used))).replace ("%l", juce::String (r.limit));
        case Status::offline: return text ("offline", es);
        case Status::full: return text ("full", es).replace ("%l", juce::String (r.limit)).replace ("%s", r.machines.joinIntoString (", "));
        default: return text ("bad", es);
    }
}
} // namespace psl::act
