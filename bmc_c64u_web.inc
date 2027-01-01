//
// bmc_c64u_web.inc - the Web Remote Control Service of the C64 Ultimate (TCP 80).
// The calls, the texts and the codes are those of software/api of the firmware of
// the 1541 Ultimate by Gideon Zweijtzer (GPL v3, github.com/GideonZ/1541ultimate).
//

enum { BENE = 200, SBAGLIATA = 400, VIETATO = 403, NON_C_E = 404, SENZA_CORPO = 412, TIPO_SBAGLIATO = 415, OCCUPATA = 423, GUASTO = 500, NON_FATTO = 501 };

const char NON_QUI[] = "This command is not supported on this architecture", NON_SI_APRE[] = "Cannot open file", NON_RISPONDE[] = "Could not obtain lock of subsystem";
const char NON_VALIDO[] = "Error detected in file format", CARICATO_MALE[] = "Upload of file failed.";



void SenzaPercento(char *s) {
    char *d = s;
    for (; *s; s++) {
        if (*s == '%' && isxdigit((unsigned char)s[1]) && isxdigit((unsigned char)s[2])) {
            const char h[3] = {s[1], s[2], 0};
            *d++ = (char)strtoul(h, nullptr, 16);
            s += 2;
        } else {
            *d++ = *s == '+' ? ' ' : *s;
        }
    }
    *d = 0;
}

class Domanda {
public:
    ~Domanda() { free(copia_); }
    bool Leggi(const char *uri) {
        if (*uri == '/') uri++;
        if (strncmp(uri, "v1/", 3) != 0 || copia_ != nullptr || (copia_ = strdup(uri + 3)) == nullptr) return false;
        strada = copia_;
        char *q = Dopo(copia_, '?'), *c = Dopo(copia_, ':'), *p = Dopo(copia_, '/');
        comando = c != nullptr && *c ? c : "none";
        if (p != nullptr && *p) {
            pezzi = split_string('/', p, pezzo, 16);
            for (int i = 0; i < pezzi; i++) {
                SenzaPercento(pezzo[i]);
                if (i > 0) intero += "/";
                intero += pezzo[i];
            }
        }
        char *uno;
        while ((uno = strsep(&q, "&")) != nullptr) {
            char *v = strchr(uno, '=');
            if (v != nullptr) *v++ = 0;
            SenzaPercento(uno);
            if (v != nullptr) SenzaPercento(v);
            if (*uno == 0) continue;
            int i = 0;
            while (i < nomi && strcmp(nome[i], uno) != 0) i++;
            if (i >= 16) continue;
            if (i == nomi) nome[nomi++] = uno;
            valore[i] = v != nullptr ? v : "";
        }
        return true;
    }
    const char *Arg(const char *n) const {
        for (int i = 0; i < nomi; i++) if (strcmp(nome[i], n) == 0) return valore[i];
        return nullptr;
    }
    const char *Arg(const char *n, const char *se_no) const { const char *v = Arg(n); return v != nullptr ? v : se_no; }
    int Numero(const char *n, int se_no) const { const char *v = Arg(n); return v != nullptr ? (int)strtol(v, nullptr, 0) : se_no; }
    const char *Pezzo(int i) const { return i < pezzi ? pezzo[i] : ""; }

    const char *strada = "", *comando = "none";
    mstring intero;
    int pezzi = 0, nomi = 0;
    char *pezzo[16];
    const char *nome[16], *valore[16];
private:
    static char *Dopo(char *s, char c) { char *p = strchr(s, c); if (p != nullptr) *p++ = 0; return p; }
    char *copia_ = nullptr;
};



class Risposta {
public:
    Risposta() : json(JSON::Obj()), errori(JSON::List()) {}
    ~Risposta() { delete json; delete errori; delete corpo_; free(dati_); }
    void Errore(const char *come, ...) {
        char t[200];
        va_list ap;
        va_start(ap, come);
        vsnprintf(t, sizeof(t), come, ap);
        va_end(ap);
        errori->add(t);
    }
    void Json(int codice) {
        json->add("errors", errori);
        errori = nullptr;
        corpo_ = new StreamRamFile(1024);
        json->render(corpo_);
        snprintf(testa_, sizeof(testa_), "HTTP/1.1 %d %s\r\nConnection: close\r\nContent-Type: application/json\r\nContent-Length: %d\r\n\r\n", codice,
                 codice == 200 ? "OK" : codice == 400 ? "Bad Request" : codice == 403 ? "Forbidden" : codice == 404 ? "Not Found" : "Unknown", corpo_->getLength());
    }
    void Sbagliata(int codice, const char *testo) { Errore("%s", testo); Json(codice); }
    void Binario(unsigned char *dati, unsigned n) {
        dati_ = dati;
        n_ = n;
        snprintf(testa_, sizeof(testa_), "HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Disposition: attachment\r\nContent-Length: %u\r\nConnection: close\r\n\r\n", n);
    }
    void Html(int codice, const char *titolo, const char *testo) {
        corpo_ = new StreamRamFile(1024);
        corpo_->format("<html><body><h1>%s</h1>\n<p>%s</p></body></html>\r\n", titolo, testo);
        snprintf(testa_, sizeof(testa_), "HTTP/1.1 %d %s\r\nConnection: close\r\nContent-Type: text/html\r\nContent-Length: %d\r\n\r\n", codice, codice == 200 ? "OK" : "Bad Request", corpo_->getLength());
    }
    void Pagina(const char *tipo, const char *dati, unsigned n) {
        fissi_ = dati;
        n_ = n;
        snprintf(testa_, sizeof(testa_), "HTTP/1.1 200 OK\r\nConnection: close\r\nContent-Type: %s\r\nContent-Length: %u\r\n\r\n", tipo, n);
    }
    void NonTrovata(void) { strcpy(testa_, "HTTP/1.1 404 Not Found\r\nConnection: close\r\n\r\n"); }
    void Manda(Filo &f) {
        if (testa_[0] == 0 || !f.Manda(testa_, strlen(testa_))) return;
        if (dati_ != nullptr) f.Manda(dati_, n_);
        if (fissi_ != nullptr) f.Manda(fissi_, n_);
        char t[1024];
        int n;
        while (corpo_ != nullptr && (n = corpo_->read(t, sizeof(t))) > 0) if (!f.Manda(t, n)) break;
    }

    JSON_Object *json;
    JSON_List *errori;
private:
    char testa_[256] = "";
    StreamRamFile *corpo_ = nullptr;
    unsigned char *dati_ = nullptr;
    const char *fissi_ = nullptr;
    unsigned n_ = 0;
};



const unsigned ALLEGATO_MAX = 32U * 1024U * 1024U;

class Allegati {
public:
    ~Allegati() { Chiudi(); }
    void Blocco(const BodyDataBlock_t &b) {
        switch (b.type) {
        case eDataStart: Apri(nullptr); break;
        case eSubHeader: {
            char t[256] = "", *n = nullptr;
            const HTTPHeaderField *c = (const HTTPHeaderField *)b.data;
            for (int i = 0; i < b.length; i++) {
                if (strcasecmp(c[i].key, "Content-Disposition") != 0) continue;
                snprintf(t, sizeof(t), "%s", c[i].value);
                n = strstr(t, "filename=\"");
                if (n == nullptr) continue;
                n += 10;
                char *fine = strchr(n, '"');
                if (fine != nullptr) *fine = 0;
            }
            Apri(n);
            break;
        }
        case eDataBlock:
            if (aperto_ != nullptr && b.length > 0) {
                UINT k = 0;
                if (lungo[quanti - 1] + b.length > ALLEGATO_MAX || f_write(aperto_, b.data, b.length, &k) != FR_OK || k != (UINT)b.length) { Chiudi(); via[quanti - 1][0] = 0; }
                else lungo[quanti - 1] += b.length;
            }
            break;
        case eDataEnd: case eTerminate: case eAbort: Chiudi(); break;
        default: break;
        }
    }
    const char *Uno(int i) const { return i < quanti ? via[i] : ""; }

    const char *estensione = "";
    int quanti = 0;
    char via[2][VIA];
    unsigned lungo[2];
private:
    void Apri(const char *nome) {
        Chiudi();
        if (quanti >= 2) return;
        via[quanti][0] = 0;
        lungo[quanti] = 0;
        aperto_ = new FIL;
        if (aperto_ == nullptr || ApriTemporaneo(aperto_, nome, estensione, via[quanti], tenuto_) != FR_OK) { delete aperto_; aperto_ = nullptr; via[quanti][0] = 0; tenuto_.Lascia(); }
        quanti++;
    }
    void Chiudi(void) {
        if (aperto_ == nullptr) return;
        if (f_close(aperto_) != FR_OK) via[quanti - 1][0] = 0;
        delete aperto_;
        aperto_ = nullptr;
        tenuto_.Lascia();
    }
    FIL *aperto_ = nullptr;
    Tenuto tenuto_;
};



struct Sessione;
struct Chiamata {
    HTTPMethod metodo;
    const char *strada, *comando;
    const char *allegato;
    void (*fai)(Sessione &);
    const char *vuole, *puo;
};
struct Sessione {
    char est[8];
    HTTPReqMessage req;
    HTTPRespMessage resp;
    Domanda d;
    Risposta r;
    Allegati a;
    const Chiamata *c = nullptr;
    c64u_fa *dopo = nullptr;
};


void Esito(Sessione &s, int e, const char *male = NON_SI_APRE, int codice = NON_C_E) {
    if (e == -100) s.r.Sbagliata(OCCUPATA, NON_RISPONDE);
    else if (e < 0) s.r.Sbagliata(codice, male);
    else s.r.Json(BENE);
}


bool UnFile(Sessione &s, const char *arg, char via[VIA]) {
    if (s.c->allegato != nullptr) {
        snprintf(via, VIA, "%s", s.a.Uno(0));
        if (via[0] == 0) s.r.Sbagliata(SBAGLIATA, CARICATO_MALE);
        return via[0] != 0;
    }
    Posto *p = new Posto;
    FILINFO *i = new FILINFO;
    const bool bene = p != nullptr && i != nullptr && Dove("/", s.d.Arg(arg, ""), p) && CheCos(*p, i) == 1;
    if (bene) strcpy(via, p->scheda);
    else s.r.Sbagliata(NON_C_E, NON_SI_APRE);
    delete p;
    delete i;
    return bene;
}



void Versione(Sessione &s) { s.r.json->add("version", REST); s.r.Json(BENE); }
void Info(Sessione &s) {
    char unico[16];
    NomeUnico(unico);
    s.r.json->add("product", PRODOTTO)->add("firmware_version", FIRMWARE)->add("fpga_version", FPGA)->add("core_version", CORE)->add("hostname", circle_nome_in_rete())->add("unique_id", unico);
    s.r.Json(BENE);
}
void Aiuto(Sessione &s) { s.r.Html(200, "This function provides some help!", "Help text."); }



int *ricordati = nullptr;
mstring **testi = nullptr;

int DiFabbrica(const c64u_cfg_una &v) { return v.tipo == 'S' ? c64u_cfg_scelta_di(v.scelte, v.fabbrica) : atoi(v.fabbrica); }
bool Ricordi(void) {
    if (ricordati != nullptr) return true;
    const int n = c64u_cfg_quante();
    int *r = new int[n];
    testi = new mstring *[n];
    if (r == nullptr || testi == nullptr) { delete[] r; return false; }
    for (int i = 0; i < n; i++) {
        c64u_cfg_una v;
        c64u_cfg_leggi_una(i, &v);
        r[i] = DiFabbrica(v);
        testi[i] = nullptr;
    }
    ricordati = r;
    return true;
}

int DallaMacchina(int v[C64U_CFG_QUANTE], bool salvati = false) {
    c64u_fa *f = Richiesta(C64U_FA_CFG_LEGGI, salvati);
    if (f == nullptr || !Dati(f, nullptr, C64U_CFG_QUANTE * sizeof(int))) { Butta(f); return -100; }
    if (!Fai(f)) return -100;
    memcpy(v, f->dati, C64U_CFG_QUANTE * sizeof(int));
    const int e = f->esito;
    Butta(f);
    return e;
}
int AllaMacchina(const int v[C64U_CFG_QUANTE]) {
    c64u_fa *f = Richiesta(C64U_FA_CFG_METTI);
    if (f == nullptr || !Dati(f, v, C64U_CFG_QUANTE * sizeof(int))) { Butta(f); return -100; }
    return FaiSolo(f);
}
int Adesso(int i, const c64u_cfg_una &v, const int *macchina) {
    const int x = v.quale >= 0 ? macchina[v.quale] : ricordati[i];
    return x >= 0 || (v.tipo == 'N' && v.quale < 0) ? x : DiFabbrica(v);
}
bool Immagine(const c64u_cfg_una &v) { return strcmp(v.voce, "REU Preload Image") == 0; }
const char *TestoAdesso(int i, const c64u_cfg_una &v) {
    if (strcmp(v.voce, "Host Name") == 0) return circle_nome_in_rete();
    if (Immagine(v)) return menu_c64u_reu_immagine();
    return testi[i] != nullptr ? testi[i]->c_str() : v.fabbrica;
}
bool Segreta(const c64u_cfg_una &v) { return strcmp(v.voce, "Network Password") == 0; }

JSON *Valore(int i, const c64u_cfg_una &v, const int *macchina) {
    char t[80];
    if (v.tipo == 'T') return new JSON_String(TestoAdesso(i, v));
    if (v.tipo == 'N') return new JSON_Integer(Adesso(i, v, macchina));
    c64u_cfg_scelta_n(v.scelte, Adesso(i, v, macchina), t, sizeof(t));
    return new JSON_String(t);
}

void ConfigsLeggi(Sessione &s) {
    int macchina[C64U_CFG_QUANTE];
    char t[80];
    if (s.d.pezzi == 0) {
        JSON_List *l = JSON::List();
        s.r.json->add("categories", l);
        for (int i = 0; i < c64u_cfg_sezioni(); i++) l->add(c64u_cfg_sezione(i));
        s.r.Json(BENE);
        return;
    }
    if (!Ricordi() || DallaMacchina(macchina) < 0) { s.r.Sbagliata(OCCUPATA, NON_RISPONDE); return; }
    bool una = false;
    for (int z = 0; z < c64u_cfg_sezioni(); z++) {
        const char *sezione = c64u_cfg_sezione(z);
        if (!pattern_match(s.d.pezzo[0], sezione)) continue;
        una = true;
        JSON_Object *o = JSON::Obj();
        s.r.json->add(sezione, o);
        for (int i = 0; i < c64u_cfg_quante(); i++) {
            c64u_cfg_una v;
            c64u_cfg_leggi_una(i, &v);
            if (strcmp(v.sezione, sezione) != 0 || Segreta(v) || (s.d.pezzi > 1 && !pattern_match(s.d.pezzo[1], v.voce))) continue;
            JSON *adesso = Valore(i, v, macchina);
            if (s.d.pezzi < 2) { o->add(v.voce, adesso); continue; }
            JSON_Object *b = JSON::Obj()->add("current", adesso);
            o->add(v.voce, b);
            if (v.tipo == 'S') {
                JSON_List *l = JSON::List();
                for (int k = 0; c64u_cfg_scelta_n(v.scelte, k, t, sizeof(t)); k++) l->add(t);
                b->add("values", l);
                b->add("default", v.fabbrica);
            } else if (v.tipo == 'N') {
                b->add("min", v.minimo)->add("max", v.massimo)->add("format", v.forma)->add("default", atoi(v.fabbrica));
            } else {
                b->add("default", v.fabbrica);
            }
        }
    }
    if (!una) { s.r.Errore("No configuration category matches '%s'.", s.d.pezzo[0]); s.r.Json(NON_C_E); return; }
    s.r.Json(BENE);
}


bool MettiVoce(Sessione &s, int i, const c64u_cfg_una &v, const char *testo, int metti[C64U_CFG_QUANTE]) {
    int n = 0;
    if (Segreta(v)) {
        if (strlen(testo) > 31) { s.r.Errore("Value '%s' is not a valid choice for item %s", testo, v.voce); return false; }
        FaiSolo(Richiesta(C64U_FA_CFG_PAROLA, 0, 0, testo));
        return true;
    }
    if (Immagine(v)) {
        if (strlen(testo) > 255) { s.r.Errore("Value '%s' is not a valid choice for item %s", testo, v.voce); return false; }
        FaiSolo(Richiesta(C64U_FA_CFG_PAROLA, 1, 0, testo));
        return true;
    }
    if (v.tipo == 'T') {
        if (v.quale >= 0) {
            if (testo[0] == 0) metti[v.quale] = 0;
        }
        if (testi[i] == nullptr) testi[i] = new mstring;
        *testi[i] = testo;
        return true;
    }
    if (v.tipo == 'N') {
        n = (int)strtol(testo, nullptr, 0);
        if (n < v.minimo || n > v.massimo) { s.r.Errore("Value %d is outside of the allowable range (%d-%d)", n, v.minimo, v.massimo); return false; }
    } else if ((n = c64u_cfg_scelta_di(v.scelte, testo)) < 0) {
        s.r.Errore("Value '%s' is not a valid choice for item %s", testo, v.voce);
        return false;
    }
    if (v.quale >= 0) metti[v.quale] = n;
    else ricordati[i] = n;
    return true;
}

void ConfigsScrivi(Sessione &s) {
    int metti[C64U_CFG_QUANTE];
    const char *valore = s.d.Arg("value");
    if (valore != nullptr && s.d.pezzi != 2) {
        s.r.Errore("When using the 'value' argument, the path should have two elements; the config category and the config item name. Given: '%s'", s.d.intero.c_str());
        s.r.Json(SBAGLIATA);
        return;
    }
    if (valore == nullptr && s.d.pezzi != 3) {
        s.r.Errore("When not using the 'value' argument, the path should have three elements; the config category and the config item name, followed by the setting. Given: '%s'", s.d.intero.c_str());
        s.r.Json(SBAGLIATA);
        return;
    }
    if (valore == nullptr) valore = s.d.pezzo[2];
    if (!Ricordi()) { s.r.Sbagliata(OCCUPATA, NON_RISPONDE); return; }
    for (int &m : metti) m = -1;
    const char *sezione = nullptr;
    for (int z = 0; z < c64u_cfg_sezioni() && sezione == nullptr; z++) if (pattern_match(s.d.pezzo[0], c64u_cfg_sezione(z))) sezione = c64u_cfg_sezione(z);
    if (sezione == nullptr) { s.r.Errore("There is no config category that matches '%s'", s.d.pezzo[0]); s.r.Json(NON_C_E); return; }
    for (int i = 0; i < c64u_cfg_quante(); i++) {
        c64u_cfg_una v;
        c64u_cfg_leggi_una(i, &v);
        if (strcmp(v.sezione, sezione) != 0 || !pattern_match(s.d.pezzo[1], v.voce)) continue;
        if (!MettiVoce(s, i, v, valore, metti)) { s.r.Json(SBAGLIATA); return; }
        Esito(s, v.quale >= 0 ? AllaMacchina(metti) : 0);
        return;
    }
    s.r.Errore("Item '%s' not found in this configuration category [%s].", s.d.pezzo[1], sezione);
    s.r.Json(NON_C_E);
}


void ConfigsTutte(Sessione &s) {
    int metti[C64U_CFG_QUANTE];
    if (s.req.ContentType == nullptr || strcasecmp(s.req.ContentType, "application/json") != 0) { s.r.Sbagliata(SBAGLIATA, "Content type should be 'application/json'."); return; }
    const unsigned n = s.a.quanti > 0 ? s.a.lungo[0] : 0;
    char *t = n > 0 && n <= 32768 && s.a.via[0][0] ? (char *)malloc(n + 1) : nullptr;
    FIL *f = t != nullptr ? new FIL : nullptr;
    UINT k = 0;
    if (f != nullptr && f_open(f, s.a.via[0], FA_READ) == FR_OK) { if (f_read(f, t, n, &k) != FR_OK) k = 0; f_close(f); }
    delete f;
    if (n == 0 || k != n || !Ricordi()) { free(t); s.r.Sbagliata(GUASTO, "Could not buffer attachment."); return; }
    t[n] = 0;
    JSON *o = nullptr;
    const int pezzi = convert_text_to_json_objects(t, n, 1024, &o, JSON_VALID_ONLY | JSON_EXACT_INTEGERS);
    if (pezzi < 0) { free(t); s.r.Errore("JSON content could not be parsed. Error: %d", pezzi); s.r.Json(SBAGLIATA); return; }
    bool bene = true;
    for (int &m : metti) m = -1;
    if (o == nullptr || o->type() != eObject) {
        s.r.Errore("Root is not an object.");
        bene = false;
    } else {
        IndexedList<const char *> *categorie = ((JSON_Object *)o)->get_keys();
        for (int c = 0; c < categorie->get_elements(); c++) {
            const char *cat = (*categorie)[c], *sezione = nullptr;
            JSON *dentro = (*((JSON_Object *)o)->get_values())[c];
            for (int z = 0; z < c64u_cfg_sezioni(); z++) if (strcasecmp(cat, c64u_cfg_sezione(z)) == 0) sezione = c64u_cfg_sezione(z);
            if (sezione == nullptr && strcasecmp(cat, "C64U Specific Settings") == 0) sezione = "U64 Specific Settings";
            if (sezione == nullptr) { s.r.Errore("'%s' is not a valid configuration category name.", cat); bene = false; continue; }
            if (dentro->type() != eObject) { s.r.Errore("Element '%s' should be an object.", cat); bene = false; continue; }
            IndexedList<const char *> *voci = ((JSON_Object *)dentro)->get_keys();
            for (int q = 0; q < voci->get_elements(); q++) {
                const char *voce = (*voci)[q];
                JSON *x = (*((JSON_Object *)dentro)->get_values())[q];
                c64u_cfg_una v;
                int i = 0;
                for (; i < c64u_cfg_quante(); i++) { c64u_cfg_leggi_una(i, &v); if (strcmp(v.sezione, sezione) == 0 && strcasecmp(v.voce, voce) == 0) break; }
                if (i == c64u_cfg_quante()) { s.r.Errore("'%s' is not a valid item name in category '%s'.", voce, sezione); bene = false; continue; }
                if (x->type() == eObject || x->type() == eList) { s.r.Errore("Value given for '%s' should be a literal.", voce); bene = false; continue; }
                if (x->type() == eBool) { s.r.Errore("Value given for '%s' cannot be of type boolean.", voce); bene = false; continue; }
                if (x->type() == eBase) { s.r.Errore("Value given for '%s' should be a string or an integer.", voce); bene = false; continue; }
                bene &= MettiVoce(s, i, v, x->type() == eString ? ((JSON_String *)x)->get_string() : x->render(), metti);
            }
        }
        if (AllaMacchina(metti) == -100) { delete o; free(t); s.r.Sbagliata(OCCUPATA, NON_RISPONDE); return; }
    }
    delete o;
    free(t);
    s.r.Json(bene ? BENE : SBAGLIATA);
}


bool UnaCategoria(Sessione &s) {
    if (s.d.pezzi <= 1) return true;
    s.r.Sbagliata(SBAGLIATA, "Path depth exceeds 1.");
    return false;
}
bool Scelta(Sessione &s, const char *sezione) { return s.d.pezzi == 0 || pattern_match(s.d.pezzo[0], sezione); }
void Elenca(Sessione &s, JSON_List *l) { for (int z = 0; z < c64u_cfg_sezioni(); z++) if (Scelta(s, c64u_cfg_sezione(z))) l->add(c64u_cfg_sezione(z)); }

void ConfigsRimetti(Sessione &s, bool fabbrica) {
    int v[C64U_CFG_QUANTE], salvati[C64U_CFG_QUANTE];
    if (!UnaCategoria(s)) return;
    if (!Ricordi() || (!fabbrica && DallaMacchina(salvati, true) < 0)) { s.r.Sbagliata(OCCUPATA, NON_RISPONDE); return; }
    for (int &m : v) m = -1;
    for (int i = 0; i < c64u_cfg_quante(); i++) {
        c64u_cfg_una u;
        c64u_cfg_leggi_una(i, &u);
        if (!Scelta(s, u.sezione)) continue;
        if (u.quale >= 0) v[u.quale] = fabbrica ? (u.tipo == 'T' ? 0 : DiFabbrica(u)) : salvati[u.quale];
        else ricordati[i] = DiFabbrica(u);
        if (Immagine(u)) FaiSolo(Richiesta(C64U_FA_CFG_PAROLA, fabbrica ? 3 : 2));
        delete testi[i];
        testi[i] = nullptr;
    }
    if (s.d.pezzi == 1) {
        JSON_List *l = JSON::List();
        s.r.json->add(fabbrica ? "reset" : "loaded", l);
        Elenca(s, l);
    }
    Esito(s, AllaMacchina(v));
}
void ConfigsCarica(Sessione &s) { ConfigsRimetti(s, false); }
void ConfigsFabbrica(Sessione &s) { ConfigsRimetti(s, true); }
void ConfigsSalva(Sessione &s) {
    int v[C64U_CFG_QUANTE], salvati[C64U_CFG_QUANTE];
    if (!UnaCategoria(s)) return;
    if (DallaMacchina(v) < 0 || DallaMacchina(salvati, true) < 0) { s.r.Sbagliata(OCCUPATA, NON_RISPONDE); return; }
    JSON_List *l = JSON::List();
    s.r.json->add("written", l);
    int cambiate = 0;
    for (int z = 0; z < c64u_cfg_sezioni(); z++) {
        const char *sezione = c64u_cfg_sezione(z);
        bool diversa = false;
        for (int i = 0; i < c64u_cfg_quante() && !diversa; i++) {
            c64u_cfg_una u;
            c64u_cfg_leggi_una(i, &u);
            diversa = u.quale >= 0 && strcmp(u.sezione, sezione) == 0 && v[u.quale] != salvati[u.quale];
        }
        if (diversa && Scelta(s, sezione)) { l->add(sezione); cambiate++; }
    }
    Esito(s, cambiate > 0 ? FaiSolo(Richiesta(C64U_FA_CFG_SALVA)) : 0, "Save failed", 424);
}



const struct { const char *nome; int unita, sottosistema; } i_drive[] = {{"a", 8, 2}, {"b", 9, 3}, {"softiec", 0, 7}};


int UnDrive(Sessione &s, int *sottosistema = nullptr) {
    for (const auto &d : i_drive) {
        if (strcasecmp(d.nome, s.d.Pezzo(0)) != 0) continue;
        if (sottosistema != nullptr) *sottosistema = d.sottosistema;
        if (d.unita == 0) s.r.Sbagliata(NON_FATTO, NON_QUI);
        return d.unita;
    }
    s.r.Errore("Invalid Drive '%s'", s.d.Pezzo(0));
    s.r.Json(SBAGLIATA);
    return 0;
}


void DallaScheda(const char *scheda, char rete[VIA]) {
    char qui[VIA];
    snprintf(qui, sizeof(qui), "%s%s", scheda[0] == '/' ? "SD:" : "", scheda);
    for (int v = 0; v < 4 && scheda[0]; v++) {
        const char *b = Volume(v);
        const size_t l = b != nullptr ? strlen(b) : 0;
        if (l > 0 && strncasecmp(qui, b, l) == 0 && qui[l] == '/') { snprintf(rete, VIA, "/%s%s", volumi[v], qui + l); return; }
    }
    snprintf(rete, VIA, "%s", scheda);
}

void DriveTutti(Sessione &s) {
    JSON_List *l = JSON::List();
    s.r.json->add("drives", l);
    for (const auto &d : i_drive) {
        JSON_Object *o = JSON::Obj();
        l->add(JSON::Obj()->add(d.nome, o));
        if (d.unita == 0) {
            o->add("enabled", false)->add("bus_id", 11)->add("type", "DOS emulation")->add("last_error", "73,U64IEC ULTIMATE DOS V1.1,00,00")->add("partitions", JSON::List());
            continue;
        }
        c64u_fa *f = Richiesta(C64U_FA_DRIVE_CHI, d.unita);
        if (f == nullptr || !Fai(f)) { s.r.Sbagliata(OCCUPATA, NON_RISPONDE); return; }
        const int m = (int)f->b;
        const char *tipo = m >= 1570 && m <= 1573 ? "1571" : m == 1581 ? "1581" : "1541";
        char rete[VIA], rom[16];
        DallaScheda(f->nome, rete);
        snprintf(rom, sizeof(rom), "%s.rom", tipo);
        o->add("enabled", m != 0)->add("bus_id", d.unita)->add("type", tipo)->add("rom", rom)->add("image_file", Coda(rete));
        char *b = strrchr(rete, '/');
        if (b != nullptr) b[b == rete ? 1 : 0] = 0; else rete[0] = 0;
        o->add("image_path", rete);
        Butta(f);
    }
    s.r.Json(BENE);
}


bool Copia(const char *da, char via[VIA]) {
    FIL *uno = new FIL, *due = new FIL;
    u8 *buf = (u8 *)malloc(16384);
    Tenuto letto, scritto;
    bool bene = uno != nullptr && due != nullptr && buf != nullptr && letto.Prendi(da, false) && f_open(uno, da, FA_READ) == FR_OK;
    if (bene && ApriTemporaneo(due, Coda(da), "", via, scritto) == FR_OK) {
        UINT n = 1, k = 0;
        while (bene && n > 0) bene = f_read(uno, buf, 16384, &n) == FR_OK && f_write(due, buf, n, &k) == FR_OK && k == n;
        if (f_close(due) != FR_OK) bene = false;
        f_close(uno);
    } else if (bene) {
        f_close(uno);
        bene = false;
    }
    free(buf);
    delete uno;
    delete due;
    return bene;
}

void DriveMonta(Sessione &s) {
    static const struct { const char *nome; int modello, comando; } tipi[] = {{"d64", 1541, 0x1520}, {"d71", 1571, 0x1520}, {"d81", 1581, 0x1520}, {"g64", 1541, 0x1530}, {"g71", 1571, 0x1530}, {nullptr, 0, 0}};
    char *via = new char[2 * VIA], *copia = via + VIA, ext[4];
    const char *chiesto = s.c->allegato != nullptr ? Coda(s.a.Uno(0)) : s.d.Arg("image", "");
    int sotto = 0, t = 0;
    const int unita = UnDrive(s, &sotto);
    if (unita != 0) {
        get_extension(chiesto, ext, false);
        const char *tipo = s.d.Arg("type", ext), *modo = s.d.Arg("mode", "readwrite");
        while (tipi[t].nome != nullptr && strcasecmp(tipi[t].nome, tipo) != 0) t++;
        const int lettura = strcasecmp(modo, "readonly") == 0, sciolto = strcasecmp(modo, "unlinked") == 0;
        if (tipi[t].nome == nullptr) {
            s.r.Errore("Invalid Type '%s'", tipo);
            s.r.Json(SBAGLIATA);
        } else if (UnFile(s, "image", via)) {
            s.r.json->add("Subsys", sotto)->add("Ftype", tipi[t].modello)->add("command", tipi[t].comando | (lettura ? 0x8000 : sciolto ? 0x4000 : 0))->add("file", chiesto);
            if (sciolto && s.c->allegato == nullptr && !Copia(via, copia)) Esito(s, -1);
            else Esito(s, FaiSolo(Richiesta(C64U_FA_MONTA, unita, tipi[t].modello << 1 | lettura, sciolto && s.c->allegato == nullptr ? copia : via)), NON_VALIDO, TIPO_SBAGLIATO);
        }
    }
    delete[] via;
}

void DriveFa(Sessione &s, int cosa) {
    const int unita = UnDrive(s);
    if (unita != 0) Esito(s, FaiSolo(Richiesta(C64U_FA_DRIVE, unita, cosa)), "Generic Error", GUASTO);
}
void DriveReset(Sessione &s) { DriveFa(s, 2); }
void DriveAcceso(Sessione &s) { DriveFa(s, 1); }
void DriveSpento(Sessione &s) { DriveFa(s, 0); }
void DriveTogli(Sessione &s) { const int unita = UnDrive(s); if (unita != 0) Esito(s, FaiSolo(Richiesta(C64U_FA_STACCA, unita))); }
void DriveModo(Sessione &s) {
    const char *modo = s.d.Arg("mode", "");
    const int unita = UnDrive(s), m = strcmp(modo, "1541") == 0 ? 1541 : strcmp(modo, "1571") == 0 ? 1571 : strcmp(modo, "1581") == 0 ? 1581 : 0;
    if (unita == 0) return;
    if (m == 0) { s.r.Errore("Invalid Drive Type '%s'", modo); s.r.Json(SBAGLIATA); return; }
    s.r.json->add("mode", modo);
    Esito(s, FaiSolo(Richiesta(C64U_FA_DRIVE, unita, m)), "Generic Error", GUASTO);
}
void DriveSciogli(Sessione &s) {
    const int unita = UnDrive(s);
    if (unita == 0) return;
    char *copia = new char[VIA];
    c64u_fa *f = Richiesta(C64U_FA_DRIVE_CHI, unita);
    if (f == nullptr || !Fai(f)) s.r.Sbagliata(OCCUPATA, NON_RISPONDE);
    else {
        if (f->nome[0] == 0) s.r.Json(BENE);
        else if (!Copia(f->nome, copia)) Esito(s, -1);
        else Esito(s, FaiSolo(Richiesta(C64U_FA_MONTA, unita, f->b << 1, copia)), NON_VALIDO, TIPO_SBAGLIATO);
        Butta(f);
    }
    delete[] copia;
}
void DriveRom(Sessione &s) { if (UnDrive(s) != 0) s.r.Sbagliata(NON_FATTO, NON_QUI); }



const char *ErroreFat(FRESULT e) {
    static const char *const t[] = {"OK!", "DISK ERROR", "INTERNAL ERROR", "DEVICE NOT READY", "FILE DOESN'T EXIST", "PATH DOESN'T EXIST", "INVALID NAME", "ACCESS DENIED", "FILE EXISTS", "INVALID OBJECT",
                                    "WRITE PROTECTED", "INVALID DRIVE", "NOT ENABLED", "NO FILESYSTEM", "MAKE FILESYSTEM ABORTED", "I/O TIMEOUT", "FILE IS IN USE", "OUT OF MEMORY"};
    return (unsigned)e < sizeof(t) / sizeof(t[0]) ? t[e] : "UNKNOWN ERROR";
}

void FileInfo(Sessione &s) {
    Posto *p = new Posto;
    FILINFO *i = new FILINFO;
    char ext[4] = "";
    if (!Dove("/", s.d.intero.c_str(), p)) s.r.Sbagliata(NON_C_E, ErroreFat(FR_NO_PATH));
    else if (CheCos(*p, i) == 0) s.r.Sbagliata(NON_C_E, ErroreFat(FR_NO_FILE));
    else {
        get_extension(i->fname, ext, true);
        s.r.json->add("files", JSON::Obj()->add("path", s.d.intero.c_str())->add("filename", i->fname)->add("size", (int)i->fsize)->add("extension", ext));
        s.r.Json(BENE);
    }
    delete p;
    delete i;
}

void DiscoNuovo(Sessione &s, int tipo, int tracce) {
    char nome[64];
    const char *chiesto = s.d.Arg("diskname");
    const int lungo = tipo == 64 ? (17 * (tracce - 35) + 683) * 256 : tipo == 71 ? 683 * 2 * 256 : 3200 * 256;
    s.r.json->add("path", s.d.intero.c_str());
    if (tipo != 81) s.r.json->add("tracks", tracce);
    snprintf(nome, sizeof(nome), "%s", chiesto != nullptr ? chiesto : Coda(s.d.intero.c_str()));
    if (chiesto == nullptr && strrchr(nome, '.') != nullptr) *strrchr(nome, '.') = 0;
    s.r.json->add("diskname", nome);
    if (tipo == 64 && (tracce < 35 || tracce > 41)) { s.r.Sbagliata(SBAGLIATA, "Track count should be between 35 and 41."); return; }
    Posto *p = new Posto;
    FILINFO *i = new FILINFO;
    if (!Dove("/", s.d.intero.c_str(), p) || p->elementi < 2) s.r.Sbagliata(GUASTO, ErroreFat(FR_NO_PATH));
    else if (Nascosto(p->scheda, false)) s.r.Sbagliata(GUASTO, ErroreFat(FR_DENIED));
    else if (CheCos(*p, i) != 0) s.r.Sbagliata(GUASTO, ErroreFat(FR_EXIST));
    else {
        c64u_fa *f = Richiesta(C64U_FA_CREA, tipo, 0, p->scheda);
        int e = -100;
        if (f != nullptr && Dati(f, nome, strlen(nome) + 1)) e = FaiSolo(f); else Butta(f);
        if (e == 0 && tracce > 35 && tipo == 64) {
            FIL *d = new FIL;
            u8 *z = (u8 *)calloc(17, 256);
            UINT k = 0;
            bool bene = d != nullptr && z != nullptr && f_open(d, p->scheda, FA_WRITE | FA_OPEN_APPEND) == FR_OK;
            if (bene) {
                for (int t = 35; t < tracce && bene; t++) bene = f_write(d, z, 17 * 256, &k) == FR_OK && k == 17 * 256;
                if (f_close(d) != FR_OK) bene = false;
            }
            free(z);
            delete d;
            if (!bene) e = -1;
        }
        if (e == 0) s.r.json->add("bytes_written", lungo);
        Esito(s, e, ErroreFat(FR_DISK_ERR), GUASTO);
    }
    delete p;
    delete i;
}
void DiscoD64(Sessione &s) { DiscoNuovo(s, 64, s.d.Numero("tracks", 35)); }
void DiscoD71(Sessione &s) { DiscoNuovo(s, 71, 70); }
void DiscoD81(Sessione &s) { DiscoNuovo(s, 81, 80); }



int Cifra(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }
bool Esadecimale(const char *t, int limite, int *v) {
    int x = 0;
    if (t == nullptr || *t == 0) return false;
    for (; *t; t++) {
        const int c = Cifra(*t);
        if (c < 0 || x > limite >> 4) return false;
        x = x << 4 | c;
    }
    *v = x;
    return true;
}
bool Indirizzo(Sessione &s, int *a) {
    if (Esadecimale(s.d.Arg("address"), 0xffff, a)) return true;
    s.r.Sbagliata(SBAGLIATA, "Invalid address");
    return false;
}

void MacchinaMenu(Sessione &s) { Esito(s, FaiSolo(Richiesta(C64U_FA_MENU))); }
void MacchinaReset(Sessione &s) { Esito(s, FaiSolo(Richiesta(C64U_FA_RESET, 1))); }
void MacchinaDaCapo(Sessione &s) { Esito(s, FaiSolo(Richiesta(C64U_FA_RESET, 0))); }
void MacchinaFerma(Sessione &s) { Esito(s, FaiSolo(Richiesta(C64U_FA_PAUSA, 1))); }
void MacchinaVai(Sessione &s) { Esito(s, FaiSolo(Richiesta(C64U_FA_PAUSA, 0))); }
void MacchinaSpegni(Sessione &s) { s.dopo = Richiesta(C64U_FA_SPEGNI); s.r.Json(BENE); }

void Scrivi(Sessione &s, int a, unsigned char *dati, unsigned n) {
    char t[16];
    snprintf(t, sizeof(t), "%04x-%04x", a, a + n - 1);
    s.r.json->add("address", t);
    c64u_fa *f = Richiesta(C64U_FA_SCRIVI, a);
    if (f == nullptr) { free(dati); s.r.Sbagliata(GUASTO, "Out of memory"); return; }
    f->dati = dati;
    f->n = n;
    Esito(s, FaiSolo(f));
}
void MacchinaScrivi(Sessione &s) {
    int a;
    if (!Indirizzo(s, &a)) return;
    const char *t = s.d.Arg("data", "");
    const int n = strlen(t) / 2;
    if (n > 128) { s.r.Sbagliata(SBAGLIATA, "Maximum length of 128 bytes exceeded. Consider using POST method with attachment."); return; }
    if (n < 1) { s.r.Sbagliata(SBAGLIATA, "Use this API call to write at least one byte!"); return; }
    if (a + n > 65536) { s.r.Sbagliata(SBAGLIATA, "Memory write exceeds location $FFFF"); return; }
    unsigned char *b = (unsigned char *)malloc(n);
    if (b == nullptr) { s.r.Sbagliata(GUASTO, "Out of memory"); return; }
    for (int i = 0; i < 2 * n; i++) {
        const int c = Cifra(t[i]);
        if (c < 0) { free(b); s.r.Errore("Invalid char '%c' at position %d.", t[i], i); s.r.Json(SBAGLIATA); return; }
        b[i / 2] = i & 1 ? b[i / 2] | c : c << 4;
    }
    Scrivi(s, a, b, n);
}
void MacchinaScriviFile(Sessione &s) {
    int a;
    if (!Indirizzo(s, &a)) return;
    FIL *f = new FIL;
    unsigned char *b = (unsigned char *)malloc(65536);
    UINT n = 0;
    const bool letto = f != nullptr && b != nullptr && s.a.Uno(0)[0] && f_open(f, s.a.Uno(0), FA_READ) == FR_OK;
    if (letto) { if (f_read(f, b, 65536, &n) != FR_OK) n = 0; f_close(f); }
    delete f;
    if (b == nullptr) s.r.Sbagliata(GUASTO, "Out of memory");
    else if (n == 0) { free(b); s.r.Sbagliata(NON_C_E, "Could not read data from attachment"); }
    else if (a + n > 65536) { free(b); s.r.Sbagliata(SBAGLIATA, "Memory write exceeds location $FFFF"); }
    else Scrivi(s, a, b, n);
}
void MacchinaLeggi(Sessione &s) {
    int a;
    if (!Indirizzo(s, &a)) return;
    const int n = s.d.Numero("length", 256);
    const char *modo = s.d.Arg("mode", "live");
    if (n < 1 || n > 65536) { s.r.Sbagliata(SBAGLIATA, "Invalid length"); return; }
    if (a + n > 65536) { s.r.Sbagliata(SBAGLIATA, "Memory read exceeds location $FFFF"); return; }
    if (strcmp(modo, "live") != 0 && strcmp(modo, "stop") != 0) { s.r.Sbagliata(SBAGLIATA, "Invalid mode"); return; }
    c64u_fa *f = Richiesta(C64U_FA_LEGGI, a);
    if (f == nullptr || !Dati(f, nullptr, n)) { Butta(f); s.r.Sbagliata(GUASTO, "Out of memory"); return; }
    if (!Fai(f)) { s.r.Sbagliata(OCCUPATA, NON_RISPONDE); return; }
    s.r.Binario(f->dati, n);
    f->dati = nullptr;
    Butta(f);
}
void MacchinaSchermo(Sessione &s) { s.r.Sbagliata(NON_C_E, "Menu screen unavailable."); }
void MacchinaMisura(Sessione &s) { s.r.Sbagliata(NON_FATTO, "The current FPGA build does not support timing measurement of the cartridge bus."); }
void MacchinaMemoria(Sessione &s) {
    static unsigned minimo = 0;
    const unsigned libera = MemoriaLibera(), tutta = MemoriaTutta();
    if (minimo == 0 || libera < minimo) minimo = libera;
    s.r.json->add("free", (int)libera)->add("min_ever_free", (int)minimo)->add("total", (int)tutta);
    s.r.Json(BENE);
}
void NonQui(Sessione &s) { s.r.Sbagliata(NON_FATTO, NON_QUI); }



void Avvia(Sessione &s, int parte) {
    char *via = new char[VIA];
    if (UnFile(s, "file", via)) Esito(s, FaiSolo(Richiesta(C64U_FA_AVVIA, parte, 0, via)), s.c->allegato != nullptr || parte < 2 ? NON_SI_APRE : NON_VALIDO, parte < 2 ? NON_C_E : TIPO_SBAGLIATO);
    delete[] via;
}
void CaricaPrg(Sessione &s) { Avvia(s, 0); }
void AvviaPrg(Sessione &s) { Avvia(s, 1); }
void AvviaCrt(Sessione &s) { Avvia(s, 2); }
void SuonaSid(Sessione &s) {
    char *via = new char[VIA];
    if (UnFile(s, "file", via)) {
        const int e = FaiSolo(Richiesta(C64U_FA_SID, s.d.Numero("songnr", 0), 0, via));
        if (e == -2) s.r.Sbagliata(SBAGLIATA, "Invalid Song Number Requested");
        else Esito(s, e, NON_VALIDO, TIPO_SBAGLIATO);
    }
    delete[] via;
}
void SuonaMod(Sessione &s) { s.r.Sbagliata(NON_FATTO, "Sampler module not available"); }



void Flusso(Sessione &s) {
    const char *n = s.d.Pezzo(0);
    if (*n == 0) { s.r.Sbagliata(NON_C_E, "No stream name given in path"); return; }
    if (strcasecmp(n, "video") != 0 && strcasecmp(n, "audio") != 0 && strcasecmp(n, "debug") != 0) { s.r.Errore("Unrecognized stream name '%s'", n); s.r.Json(NON_C_E); return; }
    s.r.Sbagliata(NON_FATTO, NON_QUI);
}

const Chiamata chiamate[] = {
    {HTTP_GET, "version", "none", nullptr, Versione, "", ""},
    {HTTP_GET, "info", "none", nullptr, Info, "", ""},
    {HTTP_GET, "help", "none", nullptr, Aiuto, " command ", ""},
    {HTTP_GET, "configs", "none", nullptr, ConfigsLeggi, "", ""},
    {HTTP_PUT, "configs", "none", nullptr, ConfigsScrivi, "", " value "},
    {HTTP_POST, "configs", "none", ".json", ConfigsTutte, "", ""},
    {HTTP_PUT, "configs", "load_from_flash", nullptr, ConfigsCarica, "", ""},
    {HTTP_PUT, "configs", "save_to_flash", nullptr, ConfigsSalva, "", ""},
    {HTTP_PUT, "configs", "reset_to_default", nullptr, ConfigsFabbrica, "", ""},
    {HTTP_GET, "drives", "none", nullptr, DriveTutti, "", ""},
    {HTTP_PUT, "drives", "mount", nullptr, DriveMonta, " image ", " type mode "},
    {HTTP_POST, "drives", "mount", "type", DriveMonta, "", " type mode "},
    {HTTP_PUT, "drives", "reset", nullptr, DriveReset, "", ""},
    {HTTP_PUT, "drives", "remove", nullptr, DriveTogli, "", ""},
    {HTTP_PUT, "drives", "on", nullptr, DriveAcceso, "", ""},
    {HTTP_PUT, "drives", "off", nullptr, DriveSpento, "", ""},
    {HTTP_PUT, "drives", "unlink", nullptr, DriveSciogli, "", ""},
    {HTTP_PUT, "drives", "load_rom", nullptr, DriveRom, " file ", ""},
    {HTTP_POST, "drives", "load_rom", ".rom", DriveRom, "", ""},
    {HTTP_PUT, "drives", "set_mode", nullptr, DriveModo, " mode ", ""},
    {HTTP_GET, "files", "info", nullptr, FileInfo, "", ""},
    {HTTP_PUT, "files", "create_d64", nullptr, DiscoD64, "", " tracks diskname "},
    {HTTP_PUT, "files", "create_d71", nullptr, DiscoD71, "", " diskname "},
    {HTTP_PUT, "files", "create_d81", nullptr, DiscoD81, "", " diskname "},
    {HTTP_PUT, "files", "create_dnp", nullptr, NonQui, " tracks ", " diskname "},
    {HTTP_PUT, "machine", "menu_button", nullptr, MacchinaMenu, "", ""},
    {HTTP_PUT, "machine", "reset", nullptr, MacchinaReset, "", ""},
    {HTTP_PUT, "machine", "reboot", nullptr, MacchinaDaCapo, "", ""},
    {HTTP_PUT, "machine", "pause", nullptr, MacchinaFerma, "", ""},
    {HTTP_PUT, "machine", "resume", nullptr, MacchinaVai, "", ""},
    {HTTP_PUT, "machine", "poweroff", nullptr, MacchinaSpegni, "", ""},
    {HTTP_PUT, "machine", "writemem", nullptr, MacchinaScrivi, " address data ", ""},
    {HTTP_POST, "machine", "writemem", ".bin", MacchinaScriviFile, " address ", ""},
    {HTTP_GET, "machine", "readmem", nullptr, MacchinaLeggi, " address ", " length mode "},
    {HTTP_GET, "machine", "menu_screen", nullptr, MacchinaSchermo, "", ""},
    {HTTP_GET, "machine", "measure", nullptr, MacchinaMisura, "", ""},
    {HTTP_GET, "machine", "heap", nullptr, MacchinaMemoria, "", ""},
    {HTTP_GET, "machine", "debugreg", nullptr, NonQui, "", ""},
    {HTTP_PUT, "machine", "debugreg", nullptr, NonQui, " value ", ""},
    {HTTP_PUT, "runners", "sidplay", nullptr, SuonaSid, " file ", " songnr "},
    {HTTP_POST, "runners", "sidplay", ".sid", SuonaSid, "", " songnr "},
    {HTTP_PUT, "runners", "load_prg", nullptr, CaricaPrg, " file ", ""},
    {HTTP_POST, "runners", "load_prg", ".prg", CaricaPrg, "", ""},
    {HTTP_PUT, "runners", "run_prg", nullptr, AvviaPrg, " file ", ""},
    {HTTP_POST, "runners", "run_prg", ".prg", AvviaPrg, "", ""},
    {HTTP_PUT, "runners", "run_crt", nullptr, AvviaCrt, " file ", ""},
    {HTTP_POST, "runners", "run_crt", ".crt", AvviaCrt, "", ""},
    {HTTP_PUT, "runners", "modplay", nullptr, SuonaMod, " file ", ""},
    {HTTP_POST, "runners", "modplay", ".mod", SuonaMod, "", ""},
    {HTTP_PUT, "streams", "start", nullptr, Flusso, " ip ", " palette "},
    {HTTP_PUT, "streams", "stop", nullptr, Flusso, "", ""},
};

bool FraQuelli(const char *lista, const char *nome) {
    const size_t l = strlen(nome);
    for (const char *p = lista; (p = strstr(p, nome)) != nullptr; p++) if (p > lista && p[-1] == ' ' && p[l] == ' ') return true;
    return false;
}

void Esegui(Sessione &s) {
    int sbagli = 0;
    for (int i = 0; i < s.d.nomi; i++) {
        if (FraQuelli(s.c->vuole, s.d.nome[i]) || FraQuelli(s.c->puo, s.d.nome[i])) continue;
        s.r.Errore("Function %s does not have parameter %s", s.c->comando, s.d.nome[i]);
        sbagli++;
    }
    for (const char *p = s.c->vuole; *p;) {
        while (*p == ' ') p++;
        char n[16];
        size_t l = strcspn(p, " ");
        if (l == 0) break;
        snprintf(n, sizeof(n), "%.*s", (int)l, p);
        p += l;
        if (s.d.Arg(n) != nullptr) continue;
        s.r.Errore("Function %s requires parameter %s", s.c->comando, n);
        sbagli++;
    }
    if (sbagli == 0) s.c->fai(s);
    else if (s.c->fai == Aiuto) s.r.Html(400, "Illegal Arguments", "Please note the following errors:<br>");
    else s.r.Json(SBAGLIATA);
}

void Allegato(BodyDataBlock_t *b) {
    Sessione &s = *(Sessione *)b->context;
    s.a.Blocco(*b);
    if (b->type == eTerminate) Esegui(s);
}

#include "bmc_c64u_pagine.inc"


void Arrivata(HTTPReqMessage *req, HTTPRespMessage *) {
    Sessione &s = *(Sessione *)req->userContext;
    if (!s.d.Leggi(req->Header.URI)) {
        const char *u = req->Header.URI;
        const size_t l = strcspn(u, "?#");
        for (const Pagina &p : pagine) if ((strlen(p.nome) == l && strncmp(p.nome, u, l) == 0) || (l == 1 && *u == '/' && strcmp(p.nome, "/index.html") == 0)) { s.r.Pagina(p.tipo, p.dati, p.lunga); return; }
        s.r.NonTrovata();
        return;
    }
    for (const Chiamata &c : chiamate) if (c.metodo == req->Header.Method && strcmp(c.strada, s.d.strada) == 0 && strcmp(c.comando, s.d.comando) == 0) s.c = &c;
    if (s.c == nullptr) { s.r.NonTrovata(); return; }
    const char *p = nullptr;
    for (unsigned h = 0; h < req->Header.FieldCount; h++) if (strcasecmp(req->Header.Fields[h].key, "X-Password") == 0) p = req->Header.Fields[h].value;
    if (!Giusta(p != nullptr ? p : "", p != nullptr ? strlen(p) : 0)) { s.r.Sbagliata(VIETATO, "Forbidden."); s.c = nullptr; return; }
    if (s.c->allegato == nullptr) { Esegui(s); return; }
    if (req->bodyType == eTotalSize && req->bodySize == 0) req->bodyType = eNoBody;
    if (s.c->allegato[0] == '.') s.a.estensione = s.c->allegato;
    else if (s.d.Arg("type") != nullptr) { snprintf(s.est, sizeof(s.est), ".%s", s.d.Arg("type")); s.a.estensione = s.est; }
    if (req->bodyType != eNoBody) setup_multipart(req, Allegato, &s);
    if (req->BodyCB == nullptr) { s.r.Sbagliata(SENZA_CORPO, "Expected Body, but got none."); s.c = nullptr; }
}

void ServiWeb(Filo &f, const u8 *, u16) {
    Sessione *s = new Sessione;
    if (s == nullptr) return;
    InitReqMessage(&s->req);
    InitRespMessage(&s->resp);
    s->req.userContext = s;
    int e = READING_SOCKET;
    while (e == READING_SOCKET) {
        const int posto = HTTP_BUFFER_SIZE - s->req._valid;
        const int n = posto > 0 ? f.Leggi(s->req._buf + s->req._valid, posto, HTTP_CONN_IDLE_TIMEOUT * 1000) : 0;
        if (n <= 0) break;
        s->req._valid += n;
        e = ProcessClientData(&s->req, &s->resp, Arrivata);
    }
    if (s->req.BodyCB != nullptr) s->req.BodyCB(s->req.BodyContext, nullptr, -1);
    if (e == WRITING_SOCKET) s->r.Manda(f);
    FaiEVai(s->dopo);
    delete s;
}
