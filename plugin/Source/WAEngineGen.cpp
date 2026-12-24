// Made by tools/port_dsp.js from web/src/dsp.js. Do not edit: change dsp.js and run the script again.
#include "WAEngine.h"
#include "WAMath.h"

namespace wa
{
static const double TAB_THROAT[] = { 4, 6, 8, 9, 12, 16 };
static const double TAB_BREATH[] = { 16, 12, 8, 6, 4, 3, 2 };
static const double TAB_SEA[] = { 16, 16, 8, 8, 4 };
static const int TAB_VARY[] = { 1, -1, 2, -2 };
static const double TAB_KEYS[2][12] =
{
    { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 },
    { 6.33, 2.68, 3.52, 5.38, 2.6, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 }
};
static const double WA_DT[] = { 0, 1, -1.13, 0.52, -0.61 };
static const double WA_HIT[] = { 1, 0.12, 0.3, 0.22, 0.55, 0.16, 0.62, 0.3, 0.85, 0.14, 0.42, 0.5, 0.7, 0.2, 0.58, 0.36 };
static const double WA_FLOW[] = { 0.5, 1, 1.5, 2, 3, 4, 6, 8 };
static const double WA_BG[] = { 1, 2, 1.4, 1.5 };
static const double WA_HB[] = { 0.3093908185224366, -0.0820541907699173, 0.030557533448480508, -0.010060780510430406, 0.0023494274735159242, -0.0001828081640853044 };
static const double WA_FIGG[] = { 1.1, 1.11, 1.08, 0.98, 1.3, 1.06, 1.18, 0.98, 1.15, 1, 1.06, 1.1, 1.04, 1.62, 1.53, 1.17, 1.75, 1.28, 1.24, 1, 1.62, 1.12, 1.33, 0.92, 1.14, 1.82, 
    0.94, 0.9, 0.91, 1.01, 0.94, 0.93, 1.12, 0.97, 1.05, 0.96, 1.06, 1.4, 1.03, 0.94, 0.89, 1.03, 0.98, 1.02, 0.92, 0.97, 0.98, 1, 0.94, 0.98, 0.88, 
    1.07, 0.92, 0.92, 0.81, 0.87, 0.83, 0.97, 1.04, 1.12, 1.11, 1.03, 1.02, 0.93, 0.67, 0.95, 1.16, 1.19, 1.2, 0.98, 1.18, 1.06, 1.02, 1.03, 1.17, 
    0.92, 0.94, 0.99, 0.96, 0.9, 0.94, 1.01, 0.85, 0.94, 0.91, 1.17, 0.95, 0.92, 1.1, 1.03, 0.95, 1.5, 0.99, 1.21, 1, 1.01, 1.1, 1.68, 0.96, 1.15, 
    1.68, 1.1, 1.28, 1.1 };
static const double WA_BELL[2][24] =
{
    { 0.5, 0.55, 1.6, 1, 0.8, 1, 1.189, 0.3, 0.8, 1.5, 0.22, 0.6, 2, 1, 0.55, 2.52, 0.22, 0.35, 3.01, 0.35, 0.28, 4.17, 0.25, 0.18 },
    { 0.501, 0.05, 1, 1, 1, 1.3, 1.002, 0.5, 1.2, 2.76, 0.35, 0.5, 3, 0.25, 0.5, 4, 0.3, 0.4, 5.4, 0.3, 0.25, 8.93, 0.16, 0.12 }
};
static const double WA_SCALE[7][7] =
{
    { 0, 2, 3, 5, 7, 8, 10 },
    { 0, 2, 3, 5, 7, 9, 10 },
    { 0, 1, 3, 5, 7, 8, 10 },
    { 0, 2, 4, 5, 7, 9, 11 },
    { 0, 2, 4, 6, 7, 9, 11 },
    { 0, 2, 4, 5, 7, 9, 10 },
    { 0, 2, 3, 5, 7, 8, 11 }
};
static const double WA_FH[5][15] =
{
    { 325, 1, 60, 700, 0.2, 80, 2700, 0.03, 170, 3800, 0.015, 180, 4950, 0.004, 200 },
    { 450, 1, 70, 800, 0.32, 80, 2830, 0.085, 110, 3800, 0.08, 130, 4950, 0.01, 135 },
    { 800, 1, 90, 1150, 0.55, 100, 2900, 0.09, 130, 3900, 0.12, 140, 4950, 0.02, 150 },
    { 400, 1, 65, 1900, 0.17, 100, 2800, 0.18, 120, 3600, 0.05, 150, 4950, 0.01, 200 },
    { 290, 1, 60, 2140, 0.27, 90, 2950, 0.1, 100, 3900, 0.08, 120, 4950, 0.02, 120 }
};
static const double WA_FL[5][15] =
{
    { 320, 1, 50, 600, 0.14, 80, 2400, 0.03, 100, 2675, 0.04, 120, 2950, 0.02, 120 },
    { 400, 1, 50, 750, 0.3, 80, 2400, 0.09, 100, 2600, 0.1, 120, 2900, 0.02, 120 },
    { 600, 1, 65, 1040, 0.45, 75, 2250, 0.35, 110, 2450, 0.32, 120, 2750, 0.1, 130 },
    { 400, 1, 50, 1620, 0.25, 80, 2400, 0.33, 100, 2800, 0.25, 120, 3100, 0.12, 120 },
    { 270, 1, 60, 1750, 0.06, 90, 2600, 0.16, 100, 3050, 0.09, 120, 3340, 0.04, 120 }
};
static const double WA_BODY[2][12] =
{
    { 290, 1, 90, 480, 0.8, 120, 1050, 0.6, 300, 2600, 0.75, 800 },
    { 105, 0.9, 40, 220, 1, 70, 420, 0.7, 150, 1500, 0.5, 600 }
};
static const double WA_CAL[23][9] =
{
    { 0.22, 0.283, 0.393, 0.528, 0.678, 0.831, 0.253, 0.326, 0.45 },
    { 0.369, 0.339, 0.246, 0.734, 0.669, 0.436, 0.3, 0.267, 0.19 },
    { 0.0606, 0.0727, 0.0872, 0.111, 0.131, 0.155, 0.177, 0.213, 0.249 },
    { 0.0886, 0.166, 0.121, 0.0884, 0.163, 0.119, 0.0882, 0.151, 0.115 },
    { 1.19, 0.78, 0.472, 1.15, 0.783, 0.485, 1.2, 0.778, 0.471 },
    { 2.41, 2.38, 2.24, 1.59, 1.57, 1.48, 1.02, 1, 0.945 },
    { 0.219, 0.309, 0.466, 0.174, 0.245, 0.369, 0.167, 0.235, 0.354 },
    { 0.163, 0.228, 0.348, 0.145, 0.203, 0.309, 0.142, 0.199, 0.303 },
    { 0.889, 0.774, 0.758, 0.434, 0.379, 0.374, 0.325, 0.283, 0.285 },
    { 0.523, 0.599, 0.697, 0.257, 0.29, 0.355, 0.219, 0.232, 0.257 },
    { 0.896, 0.84, 0.85, 1.13, 1.06, 1.09, 0.711, 0.633, 0.623 },
    { 1.39, 1.39, 1.39, 1.17, 1.15, 0.954, 0.615, 0.415, 0.332 },
    { 0, 1.76, 1.27, 0.779, 0.962, 0.85, 0.479, 0.441, 0.458 },
    { 1.22, 1.18, 0.465, 1.04, 1.05, 0.44, 0.846, 0.809, 0.431 },
    { 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 0.389, 0.294, 0.12, 0.355, 0.272, 0.113, 0.346, 0.267, 0.112 },
    { 0.237, 0.237, 0.237, 0.285, 0.285, 0.285, 0.342, 0.342, 0.342 },
    { 0.255, 0.267, 0.312, 0.159, 0.168, 0.205, 0.125, 0.132, 0.159 },
    { 0.264, 0.252, 0.241, 0.17, 0.162, 0.157, 0.102, 0.0974, 0.0952 },
    { 0.346, 0.313, 0.307, 0.388, 0.351, 0.343, 0.323, 0.298, 0.294 },
    { 0.325, 0.241, 0.255, 0.293, 0.218, 0.229, 0.276, 0.207, 0.215 },
    { 0.133, 0.134, 0.131, 0.132, 0.132, 0.13, 0.127, 0.128, 0.126 },
    { 1.46, 0.814, 0.46, 0.761, 0.607, 0.414, 0.537, 0.484, 0.38 }
};
static const Chord WA_CHORD[] = { { 1, { 0 } }, { 3, { 0, 4, 7 } }, { 3, { 0, 2, 4 } }, { 3, { 0, 1, 4 } }, { 3, { 0, 3, 4 } }, { 4, { 0, 2, 4, 6 } }, { 4, { 0, 4, 7, 8 } }, { 5, { 0, 2, 4, 6, 8 } } };
static Ev later (const Ev* e, int j) { Ev x = *e; x.v[3] -= j; return x; }
static Ev exact (double v, double steps, double n) { Ev x; x.v[2] = v; x.v[3] = steps; x.v[4] = n; x.n = 5; return x; }
static const Ev* ref (const Ev& e) { return &e; }
static double atOr0 (const std::vector<float>& s, double i) { return i < (double) s.size() ? (double) s[(size_t) i] : 0; }
static bool waTonal (int t) { return t < 4 || (t > 5 && t < 9) || (t > 14 && t < 22); }
static bool waArps (int t) { return t < 2 || t == 6 || t == 7 || (t > 14 && t < 22); }

double WAInput::rand ()
{
    this->seed = i32 (this->seed * 1664525.0 + 1013904223.0);
    return this->seed / 2147483648.0;
}

double WAInput::uni ()
{
    return (rand () + 1) * 0.5;
}

void WAInput::joinIn (double beats, double bpm)
{
    bool slow = false;
    double u = 0;
    int i = 0, n = 0, j = 0, a = 0;
    Track* T = nullptr;
    const Ins* I = nullptr;
    const EvList* E = nullptr;
    for (i = 0; i < this->ntr; i++)
    {
        T = &this->tr[i];
        I = T->I;
        n = (int) T->ev.size();
        u = std::floor (beats * T->sp + 0.0001);
        slow = (I->v[0] == 3 && I->v[4] > 0.4) || (I->v[0] == 0 && I->p[0][2] > 2);
        if (T->lev <= 0)
            continue;
        for (j = 1; j < n && j <= u; j++)
        {
            E = &T->ev[(size_t) (i32 (std::fmod (u - j, n)))];
            if (! (E->n > 0))
                continue;
            if (I->v[0] == 2 && E->e[0].v[3] > j + 0.5)
            {
                for (a = 0; a < E->n; a++)
                    hit (T, ref (later (E->e + a, j)), 60 / bpm * this->sr / T->sp);
            }
            else
            {
                if (slow)
                {
                    for (a = 0; a < E->n; a++)
                        hit (T, E->e + a, 60 / bpm * this->sr / T->sp);
                }
            }
            break;
        }
    }
}

void WAInput::restart ()
{
    int i = 0;
    for (i = 0; i < this->ntr; i++)
        this->tr[i].last = -1;
}

double WAInput::note (const Ev* E, double oct)
{
    int n = 0, i = 0, j = 0;
    double a = 0, x = 0, d = 0;
    WAEngine* e = nullptr;
    Layer* L = nullptr;
    float* p = nullptr;
    if (E->n > 4)
        return E->v[4];
    e = this->e;
    L = e->g.lead > 0 ? &e->L[e->g.lead - 1] : nullptr;
    a = L != nullptr && L->root > 0 ? L->root : e->snap (e->g.root);
    p = this->cp;
    n = 0;
    while (a > 64)
        a -= 12;
    while (a < 53)
        a += 12;
    if (E->v[0] != 0)
    {
        x = e->pitchOf (e->degree (a) + E->v[1]) + oct * 12;
        return this->tp != 0 ? e->snap (x + this->tp) : x;
    }
    e->chordOf (a);
    for (i = 0; i < e->cn; i++)
    {
        x = std::fmod ((double) e->ch[i], 12);
        for (j = 0; j < n; j++)
        {
            if (std::abs ((double) p[j] - x) < 0.5)
                break;
        }
        if (j == n)
            p[n++] = (float) x;
    }
    if (n < 2)
    {
        p[0] = 0;
        p[1] = (float) 7;
        n = 2;
    }
    for (i = 1; i < n; i++)
    {
        for (j = i; j > 0 && (double) p[j] < (double) p[j - 1]; j--)
        {
            x = (double) p[j];
            p[j] = (float) (double) p[j - 1];
            p[j - 1] = (float) x;
        }
    }
    d = std::floor (E->v[1] / n);
    x = a + (double) p[i32 (E->v[1] - d * n)] + 12 * (d + oct);
    return this->tp != 0 ? e->nearest (x + this->tp, a, e->ch, e->cn) : x;
}

void WAInput::hit (Track* T, const Ev* E, double spb)
{
    int pk = 0;
    double sr = 0, i = 0, b = 0, best = 0, f = 0, q = 0, x = 0, y = 0, br = 0;
    const Ins* I = nullptr;
    InVoice* v = nullptr;
    I = T->I;
    sr = this->sr;
    b = 0;
    best = 1e9;
    for (i = 0; i < WA_IV; i++)
    {
        v = &this->V[i32 (i)];
        x = v->on != 0 ? v->env + 0.5 : 0;
        if (x < best)
        {
            best = x;
            b = i;
        }
    }
    v = &this->V[i32 (b)];
    v->on = 1;
    v->k = i32 (I->v[0]);
    v->I = I;
    v->t = 0;
    v->rel = 0;
    v->env = 1;
    v->st = 0;
    fill (v->s, 0);
    fill (v->ph, 0);
    {
        const double t7 = (T->pan + 1) * 0.78539816;
        q = t7 + rand () * 0.03;
    }
    v->gl = std::cos (q) * 1.2;
    v->gr = std::sin (q) * 1.2;
    {
        const double t8 = T->lev * E->v[2];
        v->a = t8 * (0.94 + 0.06 * rand ());
    }
    v->len = E->v[3] * spb * 0.96;
    if (v->k == 0)
    {
        f = I->v[1] > 0 ? [&] { const double t9 = I->v[1] * std::pow ((double) 2, this->tp / 12); return t9 * (1 + 0.012 * rand ()); }() : 440 * std::pow ((double) 2, (note (E, T->oct) - 69) / 12);
        v->np = I->np;
        for (i = 0; i < v->np; i++)
        {
            v->pr[i32 (i)] = (float) (f * I->p[i32 (i)][0] / sr);
            v->pa[i32 (i)] = (float) ((double) v->pr[i32 (i)] < 0.42 ? I->p[i32 (i)][1] : 0);
            x = I->p[i32 (i)][2];
            if (I->v[1] == 0)
                x *= std::pow (330 / f, 0.4);
            v->pd[i32 (i)] = (float) std::exp (-1 / (x * sr));
        }
        v->sw = I->v[2] - 1;
        v->sd = std::exp (-1 / (I->v[3] * sr));
        v->na = I->v[5];
        v->nd = std::exp (-1 / (I->v[6] * sr));
        this->e->coef (v->c, 0, I->v[7], I->v[8]);
    }
    else
    {
        if (v->k == 1)
        {
            f = 440 * std::pow ((double) 2, (note (E, T->oct) - 69) / 12);
            fill (v->b, 0);
            v->cr = 0.5 - 0.42 * I->v[1];
            v->d = std::min<double> (WA_IB - 4, sr / f - v->cr / (1 - v->cr));
            q = std::min<double> (WA_IB - 1, std::ceil (v->d));
            x = 0;
            y = 0;
            br = 0.12 + 0.8 * I->v[1] * (0.5 + 0.5 * E->v[2]);
            pk = i32 (q * 0.17);
            for (i = 0; i < q; i++)
            {
                x += (rand () - x) * br;
                y += x;
                v->b[i32 (i)] = (float) x;
            }
            y /= q;
            for (i = 0; i < q; i++)
                v->b[i32 (i)] = (float) ((double) v->b[i32 (i)] - y);
            for (i = q - 1; i >= pk; i--)
                v->b[i32 (i)] = (float) (((double) v->b[i32 (i)] - (double) v->b[i32 (i - pk)] * 0.7) * 1.5);
            y = 0;
            for (i = 0; i < q; i++)
                y += (double) v->b[i32 (i)];
            y /= q;
            for (i = 0; i < q; i++)
                v->b[i32 (i)] = (float) ((double) v->b[i32 (i)] - y);
            v->w = q;
            v->g = std::pow (0.001, v->d / (sr * I->v[2] * std::pow (220 / f, 0.35)));
            this->e->coef (v->c, 0, I->v[3], 0.7);
            v->na = I->v[4];
            v->nd = std::exp (-1 / (0.004 * sr));
        }
        else
        {
            if (v->k == 2)
            {
                v->f = 440 * std::pow ((double) 2, (note (E, T->oct) - 69) / 12);
                v->env = 0.0001;
                for (i = 0; i < 4; i++)
                    v->ph[i32 (i)] = (float) uni ();
                v->nd = 1 - std::exp (-1 / (I->v[5] * 0.5 * sr));
                v->g = 1 - std::exp (-1 / (I->v[6] * 0.5 * sr));
            }
            else
            {
                {
                    const double t10 = std::min<double> (sr * 0.4, I->v[1] * std::pow ((double) 2, this->tp / 12));
                    v->f = t10 * (1 + 0.06 * rand ());
                }
                v->env = 1;
                v->cr = 1;
                v->w = 0;
            }
        }
    }
}

void WAInput::arp (double beats, double bpm)
{
    int i = 0;
    double a = 0, x = 0, sr = 0, u = 0, ua = 0, z = 0;
    WAEngine* e = nullptr;
    Track* T = nullptr;
    Layer* L = nullptr;
    Layer* f = nullptr;
    e = this->e;
    T = &this->tr[this->at];
    L = e->g.lead > 0 ? &e->L[e->g.lead - 1] : nullptr;
    a = L != nullptr && L->root > 0 ? L->root : e->snap (e->g.root);
    x = WA_FLOW[this->af];
    sr = this->sr;
    z = sr * 60 / bpm / x;
    f = &this->fl;
    for (i = 0; i < 24; i++)
    {
        if ((double) this->qt[i] > 0)
        {
            this->qt[i] = (float) ((double) this->qt[i] - 16);
            if ((double) this->qt[i] <= 0)
                hit (T, ref (exact ((double) this->qv[i], (double) this->qd[i] / (z * x / T->sp), (double) this->qn[i])), z * x / T->sp);
        }
    }
    u = std::floor ((beats - 0.003 * bpm / 60) * x + 0.0001);
    if (u < 0 || u == this->al)
        return;
    this->al = ua = u;
    if (a != this->ak)
    {
        this->ak = a;
        this->ao = u;
    }
    u -= this->ao;
    if (u < 0)
    {
        this->ao = this->al;
        u = 0;
    }
    f->lr = a;
    f->pitch = this->tp + (T->oct > 0 ? 12 : 0);
    e->ladder (f);
    e->phrase (this->ar - 1, ua, u, z, 0.6, 0, 0);
    for (i = 0; i < e->ec; i++)
        wait ((double) e->en[i], (double) e->ev[i] * (e->ec > 3 ? 0.55 : 1), (double) e->et[i], (double) e->ed[i]);
}

void WAInput::wait (double n, double v, double t, double d)
{
    int i = 0;
    for (i = 0; i < 24; i++)
    {
        if ((double) this->qt[i] <= 0)
        {
            this->qn[i] = (float) n;
            this->qv[i] = (float) (v * this->ag);
            this->qt[i] = (float) t;
            this->qd[i] = (float) std::max<double> (d, 0.08 * this->sr);
            return;
        }
    }
}

double WAInput::voice (InVoice* v, bool ctl)
{
    int i = 0;
    double sr = 0, x = 0, u = 0, n = 0, d = 0, p = 0;
    WAEngine* e = nullptr;
    const Ins* I = nullptr;
    float* s = nullptr;
    e = this->e;
    I = v->I;
    sr = this->sr;
    s = v->s;
    x = 0;
    n = rand ();
    if (v->k == 0)
    {
        v->sw *= v->sd;
        u = 1 + v->sw;
        d = 0;
        for (i = 0; i < v->np; i++)
        {
            v->ph[i] = (float) ((double) v->ph[i] + (double) v->pr[i] * u);
            if ((double) v->ph[i] >= 1)
                v->ph[i] = (float) ((double) v->ph[i] - 1);
            x += std::sin (6.2831853 * (double) v->ph[i]) * (double) v->pa[i];
            v->pa[i] = (float) ((double) v->pa[i] * (double) v->pd[i]);
            d += (double) v->pa[i];
        }
        v->na *= v->nd;
        e->svf (s, 0, n * v->na, (double) v->c[0], (double) v->c[1], (double) v->c[2]);
        x += e->bp * 0.9;
        v->env = d + v->na;
        if (v->env < 0.0006)
            v->on = 0;
    }
    else
    {
        if (v->k == 1)
        {
            u = v->w - v->d;
            if (u < 0)
                u += WA_IB;
            i = i32 (u);
            d = u - i;
            x = (double) v->b[i % WA_IB] * (1 - d) + (double) v->b[(i + 1) % WA_IB] * d;
            s[4] = (float) ((double) s[4] + (x - (double) s[4]) * (1 - v->cr));
            v->b[i32 (v->w)] = (float) ((double) s[4] * v->g);
            v->w = std::fmod (v->w + 1, WA_IB);
            e->svf (s, 0, x, (double) v->c[0], (double) v->c[1], (double) v->c[2]);
            v->na *= v->nd;
            x = x + e->bp * 0.8 + n * v->na * 0.4;
            s[5] = (float) ((double) s[5] + (std::abs (x) - (double) s[5]) * 0.0004);
            if (v->t > sr * 0.2 && (double) s[5] < 0.0006)
                v->on = 0;
            v->env = (double) s[5] + 0.01;
            x *= 1.5;
        }
        else
        {
            if (v->k == 2)
            {
                if (v->t > v->len)
                    v->rel = 1;
                v->env += v->rel != 0 ? -v->env * v->g : (1 - v->env) * v->nd;
                if (v->rel != 0 && v->env < 0.0006)
                    v->on = 0;
                if (ctl)
                {
                    s[8] = (float) ((double) s[8] + 5.3 * 16 / sr);
                    if ((double) s[8] > 1)
                        s[8] = (float) ((double) s[8] - 1);
                    s[9] = (float) ((double) s[9] + (rand () - (double) s[9]) * 0.02);
                    u = std::min<double> (1, v->t / (0.35 * sr));
                    d = I->v[7] * u * std::sin (6.2831853 * (double) s[8]) + (double) s[9] * 12;
                    v->pr[0] = (float) (v->f * std::pow ((double) 2, (d - I->v[2]) / 1200) / sr);
                    v->pr[1] = (float) (v->f * std::pow ((double) 2, (d + I->v[2]) / 1200) / sr);
                    v->pr[2] = (float) (v->f * 0.5 / sr);
                    if (I->v[9] != 0)
                    {
                        u = I->v[9] == 1;
                        e->coef (v->c, 0, std::max<double> (v->f, u != 0 ? 760 : 430), 0.16);
                        e->coef (v->c, 3, u != 0 ? 1180 : 820, 0.12);
                    }
                    else
                        e->coef (v->c, 0, std::min<double> (9000, v->f * (I->v[3] + I->v[4] * 3 * std::exp (-v->t / (0.11 * sr))) + 60), I->v[4] > 5 ? 0.35 : 0.9);
                }
                for (i = 0; i < 2; i++)
                {
                    d = (double) v->pr[i];
                    p = (double) v->ph[i] + d;
                    if (p >= 1)
                        p -= 1;
                    v->ph[i] = (float) p;
                    u = 2 * p - 1;
                    if (p < d)
                    {
                        u -= 2 * p / d - p / d * (p / d) - 1;
                    }
                    else
                    {
                        if (p > 1 - d)
                        {
                            p = (p - 1) / d;
                            u -= p * p + 2 * p + 1;
                        }
                    }
                    x += (u * I->v[1] + std::sin (6.2831853 * (double) v->ph[i]) * (1 - I->v[1])) * 0.5;
                    if (I->v[2] == 0)
                    {
                        x *= 2;
                        break;
                    }
                }
                if (I->v[10] > 0)
                {
                    v->ph[2] = (float) ((double) v->ph[2] + (double) v->pr[2]);
                    if ((double) v->ph[2] >= 1)
                        v->ph[2] = (float) ((double) v->ph[2] - 1);
                    x += std::sin (6.2831853 * (double) v->ph[2]) * I->v[10];
                }
                x += n * I->v[8] * (1 + 2 * std::exp (-v->t / (0.05 * sr)));
                if (I->v[9] != 0)
                {
                    e->svf (s, 0, x, (double) v->c[0], (double) v->c[1], (double) v->c[2]);
                    u = e->bp * 0.16;
                    e->svf (s, 2, x, (double) v->c[3], (double) v->c[4], (double) v->c[5]);
                    x = (u + e->bp * 0.09) * 2.4;
                }
                else
                    x = e->svf (s, 2, e->svf (s, 0, x, (double) v->c[0], (double) v->c[1], (double) v->c[2]), (double) v->c[0], (double) v->c[1], (double) v->c[2]);
                x *= v->env * 0.6;
            }
            else
            {
                u = v->t / sr;
                if (v->st < I->v[7] - 1 && u > 0.011 * (v->st + 1) * (I->v[8] > 0.8 ? 6 : 1))
                {
                    v->st++;
                    v->w = v->t;
                }
                d = (v->t - v->w) / sr;
                v->env = d < I->v[4] ? d / I->v[4] : std::exp (-(d - I->v[4]) / (v->st < I->v[7] - 1 ? 0.006 : I->v[5]));
                if (d < I->v[4])
                    v->env *= v->env;
                if (ctl)
                {
                    p = std::min<double> (1, u / (I->v[4] + I->v[5]));
                    e->coef (v->c, 0, v->f * std::pow (I->v[6], p), I->v[2]);
                }
                if (I->v[8] > 0)
                {
                    if (uni () < 0.05)
                        v->cr = uni () > I->v[8] * 0.6 ? 1.8 : 0.1;
                    s[4] = (float) ((double) s[4] + (v->cr - (double) s[4]) * 0.1);
                    n *= (double) s[4];
                }
                x = e->svf (s, 0, n, (double) v->c[0], (double) v->c[1], (double) v->c[2]);
                x = I->v[3] != 0 ? n - I->v[2] * e->bp - x : e->bp * 1.2;
                x *= v->env;
                if (v->t > (I->v[4] + 0.02 * I->v[7]) * sr && v->env < 0.0006 && v->st >= I->v[7] - 1)
                    v->on = 0;
            }
        }
    }
    if (v->k != 2 && v->rel != 0)
    {
        v->a *= 0.9992;
        if (v->a < 0.0005)
            v->on = 0;
    }
    v->t++;
    return x * v->a;
}

void WAInput::run (double beats, double bpm, bool play, bool ctl)
{
    double u = 0, x = 0, l = 0, r = 0, q0 = 0, q1 = 0, q2 = 0, q3 = 0, h = 0, g = 0, w = 0;
    int i = 0, a = 0;
    Track* T = nullptr;
    const EvList* E = nullptr;
    InVoice* v = nullptr;
    std::vector<float>* R = nullptr;
    int* I = nullptr;
    float* z = nullptr;
    l = 0;
    r = 0;
    beats *= this->sp;
    bpm *= this->sp;
    if (play && this->join && ctl)
    {
        this->join = 0 != 0;
        if (beats > 0.02)
            joinIn (beats, bpm);
    }
    if (play && this->id >= 0 && ctl)
    {
        for (i = 0; i < this->ntr; i++)
        {
            T = &this->tr[i];
            if (this->ar > 0 && this->at >= 0 && (((i == this->at || T->I->v[0] == 1) || T->I->v[0] == 2) || (T->I->v[0] == 0 && T->I->v[1] == 0)))
                continue;
            u = std::floor (beats * T->sp + 0.0001);
            if (u != T->last)
            {
                T->last = u;
                E = &T->ev[(size_t) (i32 (std::fmod (std::fmod (u, (int) T->ev.size()) + (int) T->ev.size(), (int) T->ev.size())))];
                if ((E->n > 0) && T->lev > 0)
                {
                    for (a = 0; a < E->n; a++)
                        hit (T, E->e + a, 60 / bpm * this->sr / T->sp);
                }
            }
        }
    }
    if (play && ctl && this->ar > 0 && this->at >= 0)
        arp (beats, bpm);
    if (! play && ctl)
    {
        for (i = 0; i < WA_IV; i++)
        {
            if (this->V[i].on != 0 && this->V[i].k == 2)
                this->V[i].rel = 1;
        }
    }
    for (i = 0; i < WA_IV; i++)
    {
        v = &this->V[i];
        if (! (v->on != 0))
            continue;
        x = voice (v, ctl);
        l += x * v->gl;
        r += x * v->gr;
    }
    if (this->id < 0 && l == 0 && r == 0 && this->quiet > this->sr * 4)
    {
        this->oL = 0;
        this->oR = 0;
        return;
    }
    this->quiet = l == 0 && r == 0 ? this->quiet + 1 : 0;
    R = this->rb;
    I = this->ri;
    q0 = (double) R[0][(size_t) (I[0])];
    q1 = (double) R[1][(size_t) (I[1])];
    q2 = (double) R[2][(size_t) (I[2])];
    q3 = (double) R[3][(size_t) (I[3])];
    h = (q0 + q1 + q2 + q3) * 0.5;
    g = 0.8;
    z = this->rl;
    w = this->room;
    z[0] = (float) ((double) z[0] + (q0 - h - (double) z[0]) * 0.45);
    z[1] = (float) ((double) z[1] + (q1 - h - (double) z[1]) * 0.45);
    z[2] = (float) ((double) z[2] + (q2 - h - (double) z[2]) * 0.45);
    z[3] = (float) ((double) z[3] + (q3 - h - (double) z[3]) * 0.45);
    R[0][(size_t) (I[0])] = (float) (l * 0.5 + (double) z[0] * g);
    R[1][(size_t) (I[1])] = (float) (r * 0.5 + (double) z[1] * g);
    R[2][(size_t) (I[2])] = (float) ((l - r * 0.3) * 0.5 + (double) z[2] * g);
    R[3][(size_t) (I[3])] = (float) ((r - l * 0.3) * 0.5 + (double) z[3] * g);
    for (i = 0; i < 4; i++)
    {
        if (++I[i] >= (int) R[i].size())
            I[i] = 0;
    }
    this->oL = (l + (q0 + q2) * w * 1.3) * this->lev;
    this->oR = (r + (q1 + q3) * w * 1.3) * this->lev;
}

void WAChannel::clear ()
{
    fill (this->s, 0);
    fill (this->cl, 0);
    fill (this->cr, 0);
    fill (this->el, 0);
    fill (this->er, 0);
    this->rv.clear ();
    fill (this->ro, 0);
    fill (this->rq, 0);
    this->ru = false;
    this->rst = -1;
    this->rk = 0;
    this->env = 0;
    this->gr = 1;
    this->first = true;
}

void WAChannel::eq (int o, int kind, double f, double db, double Q)
{
    int u = 0;
    double A = 0, w = 0, cs = 0, al = 0, a0 = 0, r = 0;
    float* c = nullptr;
    A = std::pow ((double) 10, db / 40);
    w = 6.2831853 * std::min<double> (f, this->sr * 0.45) / this->sr;
    cs = std::cos (w);
    al = std::sin (w) / (2 * Q);
    c = this->c;
    r = 2 * std::sqrt (A) * al;
    if (kind == 1)
    {
        a0 = 1 + al / A;
        c[o] = (float) ((1 + al * A) / a0);
        c[o + 1] = (float) (-2 * cs / a0);
        c[o + 2] = (float) ((1 - al * A) / a0);
        c[o + 3] = (float) (double) c[o + 1];
        c[o + 4] = (float) ((1 - al / A) / a0);
        return;
    }
    u = kind == 0 ? 1 : -1;
    a0 = A + 1 + u * (A - 1) * cs + r;
    c[o] = (float) (A * (A + 1 - u * (A - 1) * cs + r) / a0);
    c[o + 1] = (float) (u * 2 * A * (A - 1 - u * (A + 1) * cs) / a0);
    c[o + 2] = (float) (A * (A + 1 - u * (A - 1) * cs - r) / a0);
    c[o + 3] = (float) (-u * 2 * (A - 1 + u * (A + 1) * cs) / a0);
    c[o + 4] = (float) ((A + 1 + u * (A - 1) * cs - r) / a0);
}

double WAChannel::bq (int o, int z, double x)
{
    double y = 0;
    float* c = nullptr;
    float* s = nullptr;
    c = this->c;
    s = this->s;
    y = (double) c[o] * x + (double) s[z];
    s[z] = (float) ((double) c[o + 1] * x - (double) c[o + 3] * y + (double) s[z + 1]);
    s[z + 1] = (float) ((double) c[o + 2] * x - (double) c[o + 4] * y);
    return y;
}

double WAChannel::sv (int o, int z, double x, bool hi)
{
    double v3 = 0, v1 = 0, v2 = 0;
    float* c = nullptr;
    float* s = nullptr;
    c = this->c;
    s = this->s;
    v3 = x - (double) s[z + 1];
    v1 = (double) c[o] * (double) s[z] + (double) c[o + 1] * v3;
    v2 = (double) s[z + 1] + (double) c[o + 1] * (double) s[z] + (double) c[o + 2] * v3;
    s[z] = (float) (2 * v1 - (double) s[z]);
    s[z + 1] = (float) (2 * v2 - (double) s[z + 1]);
    return hi ? x - (double) c[o + 3] * v1 - v2 : v2;
}

void WAChannel::svc (int o, double f, double k)
{
    double g = 0;
    float* c = nullptr;
    c = this->c;
    g = std::tan (3.14159265 * std::min<double> (f, this->sr * 0.45) / this->sr);
    c[o] = (float) (1 / (1 + g * (g + k)));
    c[o + 1] = (float) (g * (double) c[o]);
    c[o + 2] = (float) (g * (double) c[o + 1]);
    c[o + 3] = (float) k;
}

void WAChannel::ctl ()
{
    double k = 0, sr = 0, t = 0;
    ChanP* p = nullptr;
    ChanP* q = nullptr;
    p = &this->p;
    q = &this->q;
    sr = this->sr;
    glide ();
    k = 1.414 * std::pow (0.08, p->rs);
    svc (0, p->hp, k);
    svc (4, p->lp, k);
    eq (8, 0, 130, p->lo, 0.7);
    eq (13, 1, p->mf, p->md, 0.8);
    eq (18, 2, 5500, p->hi, 0.7);
    this->dk = 1 + p->dr * p->dr * 45;
    this->dg = 0.18 / std::tanh (0.18 * this->dk);
    this->et = std::min<double> ((int) this->el.size() - 8, q->et * 60 / this->bpm * sr);
    if (this->first)
        this->ed = this->et;
    this->ec = 1 - std::exp (-6.2831853 * 600 * std::pow ((double) 25, p->eo) / sr);
    t = std::min<double> (1, std::max<double> (0, p->pn + 1));
    this->gl = std::min<double> (1, 1 - p->pn);
    this->gr2 = t;
    this->first = false;
}

void WAChannel::run (double l, double r)
{
    int i = 0;
    double sr = 0, f = 0, x = 0, y = 0, a = 0, b = 0, m = 0, d = 0, u = 0, v = 0, n = 0, w = 0;
    ChanP* p = nullptr;
    float* s = nullptr;
    if (! this->want && this->f == 0)
    {
        if (this->act)
        {
            this->act = false;
            clear ();
        }
        this->tl = this->ol = l;
        this->tr = this->or_ = r;
        return;
    }
    this->act = true;
    if ((this->cnt++ & 15) == 0)
        ctl ();
    this->f += ((this->want ? 1 : 0) - this->f) * 0.002;
    if (! this->want && this->f < 0.0005)
        this->f = 0;
    p = &this->p;
    s = this->s;
    sr = this->sr;
    f = this->f;
    x = l;
    y = r;
    if (p->dr > 0.001)
    {
        x = std::tanh (x * this->dk) * this->dg;
        y = std::tanh (y * this->dk) * this->dg;
    }
    if (p->cp > 0.001)
    {
        a = std::max<double> (std::abs (x), std::abs (y));
        this->env += (a - this->env) * (a > this->env ? 1 - std::exp (-1 / (0.004 * sr)) : 1 - std::exp (-1 / (0.14 * sr)));
        b = 0.35 * std::pow (0.09, p->cp);
        a = this->env > b ? std::pow (this->env / b, -0.85 * p->cp) : 1;
        this->gr += (a - this->gr) * 0.01;
        a = this->gr * std::pow (0.35 / b, 0.6 * p->cp);
        x *= a;
        y *= a;
    }
    if (p->hp > 20.5)
    {
        x = sv (0, 0, x, true);
        y = sv (0, 2, y, true);
    }
    if (p->lp < 19900)
    {
        x = sv (4, 4, x, false);
        y = sv (4, 6, y, false);
    }
    this->cl[this->cw] = (float) x;
    this->cr[this->cw] = (float) y;
    if (p->ch > 0.001)
    {
        this->cph += p->cr / sr;
        if (this->cph >= 1)
            this->cph -= 1;
        u = std::sin (6.2831853 * this->cph);
        v = std::cos (6.2831853 * this->cph);
        m = std::min<double> (4000, 0.011 * sr);
        a = std::min<double> (m * 0.6, 0.0035 * sr / std::max<double> (0.6, p->cr));
        d = m + a * u;
        i = i32 (d);
        n = d - i;
        b = (double) this->cl[(this->cw - i) & 4095];
        b += ((double) this->cl[(this->cw - i - 1) & 4095] - b) * n;
        d = m * 1.25 + a * v;
        i = i32 (d);
        n = d - i;
        w = (double) this->cr[(this->cw - i) & 4095];
        w += ((double) this->cr[(this->cw - i - 1) & 4095] - w) * n;
        a = p->ch * 0.75;
        d = 1 / std::sqrt (1 + a * a);
        x = (x + b * a) * d;
        y = (y + w * a) * d;
    }
    this->cw = (this->cw + 1) & 4095;
    x = bq (18, 20, bq (13, 14, bq (8, 8, x)));
    y = bq (18, 22, bq (13, 16, bq (8, 10, y)));
    this->tl = l + (x - l) * f;
    this->tr = r + (y - r) * f;
    m = (int) this->el.size() - 1;
    this->ed += (this->et - this->ed) * 0.0004;
    d = this->ed;
    i = i32 (d);
    n = d - i;
    a = (double) this->el[(size_t) ((this->ew - i) & i32 (m))];
    a += ((double) this->el[(size_t) ((this->ew - i - 1) & i32 (m))] - a) * n;
    b = (double) this->er[(size_t) ((this->ew - i) & i32 (m))];
    b += ((double) this->er[(size_t) ((this->ew - i - 1) & i32 (m))] - b) * n;
    if (p->em > 0.0005)
    {
        s[24] = (float) ((double) s[24] + (a - (double) s[24]) * this->ec);
        s[25] = (float) ((double) s[25] + (b - (double) s[25]) * this->ec);
        a = (double) s[24];
        b = (double) s[25];
        u = (x + y) * 0.5;
        v = p->es;
        w = p->ef;
        this->el[(size_t) (this->ew)] = (float) (x + (u * 1.2 - x) * v + (a + (b - a) * v) * w);
        this->er[(size_t) (this->ew)] = (float) (y * (1 - v) + (b + (a - b) * v) * w);
        x += a * p->em * 1.2;
        y += b * p->em * 1.2;
    }
    else
    {
        this->el[(size_t) (this->ew)] = 0;
        this->er[(size_t) (this->ew)] = 0;
    }
    this->ew = (this->ew + 1) & i32 (m);
    if (this->rk < 128)
    {
        i = this->rk++;
        this->ri[i] = (float) x;
        this->rj[i] = (float) y;
        if (this->ru)
        {
            a = 1 - p->rm * 0.45;
            x = x * a + (double) this->ro[i] * p->rm * 1.9;
            y = y * a + (double) this->rq[i] * p->rm * 1.9;
        }
    }
    a = (x + y) * 0.5;
    b = (x - y) * 0.5 * p->wd;
    x = (a + b) * this->gl;
    y = (a - b) * this->gr2;
    this->ol = l + (x - l) * f;
    this->or_ = r + (y - r) * f;
    if (this->ol != this->ol || this->or_ != this->or_)
    {
        clear ();
        this->ol = l;
        this->or_ = r;
    }
}

double WAFile::wrap (double x)
{
    double L = 0;
    L = this->len;
    x -= std::floor (x / L) * L;
    x += this->o0;
    if (x >= this->n)
        x -= this->n;
    return x;
}

double WAFile::rd (const float* B, double x)
{
    double f = 0, a = 0, b = 0, c = 0, d = 0, c1 = 0, c2 = 0, c3 = 0;
    int n = 0, i = 0;
    n = this->n;
    i = i32 (x);
    f = x - i;
    a = (double) B[i != 0 ? i - 1 : n - 1];
    b = (double) B[i];
    c = (double) B[i + 1 < n ? i + 1 : i + 1 - n];
    d = (double) B[i + 2 < n ? i + 2 : i + 2 - n];
    c1 = (c - a) * 0.5;
    c2 = a - 2.5 * b + 2 * c - 0.5 * d;
    c3 = (d - a) * 0.5 + (b - c) * 1.5;
    return ((c3 * f + c2) * f + c1) * f + b;
}

double WAFile::seek (double nx, double want)
{
    double r = 0, bv = 0, v = 0, e = 0, b = 0;
    int R = 0, H = 0, best = 0, d = 0, q = 0, st = 0, k = 0, lo = 0, hi = 0, s = 0, bb = 0;
    const float* m = nullptr;
    double* z = nullptr;
    R = i32 (this->sr * 0.011);
    m = this->m;
    H = this->H;
    r = this->rt;
    best = 0;
    bv = -1e9;
    z = this->zz;
    k = 0;
    if (std::abs (nx - want) < 0.75)
        return nx;
    for (q = 0; q < H; q += 12)
        z[k++] = (double) m[i32 (wrap (nx + q * r))];
    for (st = 0; st < 2; st++)
    {
        lo = st != 0 ? best - 5 : -R;
        hi = st != 0 ? best + 5 : R;
        s = st != 0 ? 1 : 6;
        bv = -1e9;
        bb = best;
        for (d = lo; d <= hi; d += s)
        {
            v = 0;
            e = 1e-5;
            k = 0;
            for (q = 0; q < H; q += 12)
            {
                b = (double) m[i32 (wrap (want + d + q * r))];
                v += z[k++] * b;
                e += b * b;
            }
            v /= std::sqrt (e);
            if (v > bv)
            {
                bv = v;
                bb = d;
            }
        }
        best = bb;
    }
    return want + best;
}

void WAFile::run (double beats, bool play)
{
    bool sy = false;
    double spb = 0, w = 0, nx = 0, L = 0, g = 0, pa = 0, pb = 0, h = 0;
    int on = 0, c = 0;
    if (! (this->n != 0) || (! (this->use != 0) && this->f == 0))
    {
        this->oL = 0;
        this->oR = 0;
        this->first = true;
        return;
    }
    on = play && this->use != 0 ? 1 : 0;
    this->f += (on > this->f ? 1 : -1) * 1 / (0.006 * this->sr);
    if (this->f > 1)
        this->f = 1;
    if (this->f <= 0)
    {
        this->f = 0;
        this->oL = 0;
        this->oR = 0;
        this->first = true;
        return;
    }
    if (this->first || ++this->c >= this->H)
    {
        spb = 60 * this->sr / this->bpm;
        sy = this->sp > 0;
        this->o0 = i32 (std::min<double> (this->n - 1, std::max<double> (0, this->off * this->sr)));
        this->len = std::max<double> (this->sr * 0.05, sy ? std::min<double> (this->n, this->beats * spb) : this->n);
        if (! sy)
            this->o0 = 0;
        this->rt = std::pow ((double) 2, this->tr / 12);
        if (sy)
            w = beats * this->sp * spb;
        else
        {
            this->x = this->first ? 0 : this->x + this->H;
            w = this->x;
        }
        this->c = 0;
        w -= std::floor (w / this->len) * this->len;
        if (this->first)
        {
            this->a = this->b = w;
            this->first = false;
        }
        else
        {
            this->a = this->b + this->H * this->rt;
            nx = this->a;
            L = this->len;
            nx -= jsround ((nx - w) / L) * L;
            this->b = seek (nx, w);
        }
        this->pos = wrap (w) / this->n;
    }
    c = this->c;
    g = (double) this->win[(size_t) (c)];
    pa = wrap (this->a + c * this->rt);
    pb = wrap (this->b + c * this->rt);
    h = (1 - g) * this->f;
    g *= this->f;
    if (this->a == this->b)
    {
        this->oL = rd (this->l, pa) * this->f;
        this->oR = rd (this->r, pa) * this->f;
        return;
    }
    this->oL = rd (this->l, pa) * h + rd (this->l, pb) * g;
    this->oR = rd (this->r, pa) * h + rd (this->r, pb) * g;
}

double WAEngine::rand ()
{
    this->seed = i32 (this->seed * 1664525.0 + 1013904223.0);
    return this->seed / 2147483648.0;
}

double WAEngine::uni ()
{
    return (rand () + 1) * 0.5;
}

void WAEngine::coef (float* c, int o, double fc, double k)
{
    double f = 0, g = 0;
    f = std::min<double> (std::max<double> (fc, 10), this->sr * 0.45);
    g = std::tan (PI_ * f / this->sr);
    c[o] = (float) (1 / (1 + g * (g + k)));
    c[o + 1] = (float) (g * (double) c[o]);
    c[o + 2] = (float) (g * (double) c[o + 1]);
}

void WAEngine::setX ()
{
    coef (this->cLo, 0, this->g.xlo, 1.41421356);
    coef (this->cHi, 0, this->g.xhi, 1.41421356);
}

void WAEngine::setG ()
{
    double h = 0;
    h = this->g.heat;
    this->hk = 1 + h * h * 40;
    this->hg = 0.16 / std::tanh (0.16 * this->hk);
    this->relE = std::exp (-1 / (this->g.react * this->sr));
}

double WAEngine::svf (float* st, int o, double x, double a1, double a2, double a3)
{
    double ic1 = 0, ic2 = 0, v3 = 0, v1 = 0, v2 = 0;
    ic1 = (double) st[o];
    ic2 = (double) st[o + 1];
    v3 = x - ic2;
    v1 = a1 * ic1 + a2 * v3;
    v2 = ic2 + a2 * ic1 + a3 * v3;
    st[o] = (float) (2 * v1 - ic1);
    st[o + 1] = (float) (2 * v2 - ic2);
    this->bp = v1;
    return v2;
}

double WAEngine::vcf (float* st, int o, double x, double g, double k)
{
    double a = 0, v3 = 0, v1 = 0, v2 = 0, d = 0;
    a = 1 / (1 + g * (g + 1.848));
    v3 = x - (double) st[o + 1];
    v1 = a * (double) st[o] + g * a * v3;
    v2 = (double) st[o + 1] + g * a * (double) st[o] + g * g * a * v3;
    st[o] = (float) (2 * v1 - (double) st[o]);
    st[o + 1] = (float) (2 * v2 - (double) st[o + 1]);
    x = v2;
    d = (double) st[o + 2];
    k += 0.6 * d * d / (1 + d * d);
    a = 1 / (1 + g * (g + k));
    v3 = x - (double) st[o + 3];
    v1 = a * d + g * a * v3;
    v2 = (double) st[o + 3] + g * a * d + g * g * a * v3;
    st[o + 2] = (float) (2 * v1 - d);
    st[o + 3] = (float) (2 * v2 - (double) st[o + 3]);
    return v2;
}

double WAEngine::lp4 (float* st, int o, double x, const float* c)
{
    return svf (st, o + 2, svf (st, o, x, (double) c[0], (double) c[1], (double) c[2]), (double) c[0], (double) c[1], (double) c[2]);
}

double WAEngine::hp4 (float* st, int o, double x, const float* c)
{
    double lp = 0, h = 0;
    lp = svf (st, o, x, (double) c[0], (double) c[1], (double) c[2]);
    h = x - 1.41421356 * this->bp - lp;
    lp = svf (st, o + 2, h, (double) c[0], (double) c[1], (double) c[2]);
    return h - 1.41421356 * this->bp - lp;
}

void WAEngine::trigger (int kind)
{
    int i = 0;
    bool hit = false;
    Layer* L = nullptr;
    hit = false;
    for (i = 0; i < WA_L; i++)
    {
        L = &this->L[i];
        if (L->on && L->mode >= 2 && ((kind == 2 || (L->src == 2 && kind < 2)) || L->src == kind))
        {
            L->trigClock = this->clock;
            L->cyc = -1;
            L->fired = true;
            hit = true;
        }
    }
    if (hit)
        this->trigs++;
}

void WAEngine::noteOn (double n, double vel)
{
    double best = 0, sc = 0;
    int b = 0, i = 0;
    Voice* v = nullptr;
    b = -1;
    for (i = 0; i < WA_V; i++)
    {
        if (this->V[i].note == n)
        {
            b = i;
            break;
        }
    }
    if (b < 0)
    {
        best = 1e18;
        for (i = 0; i < WA_V; i++)
        {
            v = &this->V[i];
            sc = v->age + (v->gate != 0 ? 1e12 : 0);
            if (sc < best)
            {
                best = sc;
                b = i;
            }
        }
    }
    v = &this->V[b];
    if (! (v->gate != 0))
        this->held++;
    v->note = n;
    v->gate = 1;
    v->vel = 0.25 + 0.75 * vel;
    v->age = ++this->age;
    if (! this->playing && this->held == 1)
    {
        this->pos = 0;
        for (i = 0; i < WA_L; i++)
        {
            this->L[i].cyc = -1;
            this->L[i].step = -1;
        }
    }
    this->g.root = n;
    for (i = 0; i < WA_L; i++)
        this->L[i].hn = 0;
    trigger (0);
}

void WAEngine::noteOff (double n)
{
    int i = 0;
    for (i = 0; i < WA_V; i++)
    {
        if (this->V[i].note == n && this->V[i].gate != 0)
        {
            this->V[i].gate = 0;
            this->held--;
        }
    }
}

double WAEngine::calOf (int t, double a, double b)
{
    int i = 0, j = 0;
    double x = 0, y = 0, u = 0, w = 0;
    const double* c = nullptr;
    c = WA_CAL[t];
    x = a * 2;
    y = b * 2;
    i = std::min<int> (1, i32 (x));
    j = std::min<int> (1, i32 (y));
    x -= i;
    y -= j;
    u = c[i * 3 + j] * (1 - y) + c[i * 3 + j + 1] * y;
    w = c[i * 3 + 3 + j] * (1 - y) + c[i * 3 + 4 + j] * y;
    return u * (1 - x) + w * x;
}

void WAEngine::clearLayer (Layer* L)
{
    int q = 0, v = 0;
    fill (L->s, 0);
    fill (L->k, 0);
    fill (L->ve, 0);
    L->step = -1;
    fill (L->osg, 0);
    fill (L->age, 0);
    fill (L->bx, 0);
    fill (L->by, 0);
    fill (L->bl8, 0);
    L->hct = 0;
    fill (L->hw, 0);
    for (q = 0; q < 5; q++)
        fill (L->hs[q], 0);
    fill (L->ht, 0);
    L->hr0 = -1;
    fill (L->ga, 0);
    fill (L->dl, 0);
    fill (L->xs, 0);
    fill (L->fs, 0);
    fill (L->zl, 0);
    fill (L->zr, 0);
    fill (L->hl, 0);
    fill (L->hr, 0);
    for (v = 0; v < WA_V; v++)
    {
        fill (L->cl[v], 0);
        fill (L->cr[v], 0);
    }
}

void WAEngine::spawn (Layer* L, double f, double amp, double dec, double sweep, double q)
{
    double p = 0, sr = 0;
    int i = 0;
    i = L->gi;
    L->gi = (i + 1) % WA_G;
    p = uni ();
    sr = this->sr;
    L->ga[i] = (float) amp;
    L->gq[i] = (float) q;
    L->gp[i] = 0;
    L->gf[i] = (float) std::min<double> (0.45, f / sr);
    L->gd[i] = (float) std::exp (-1 / (dec * sr));
    L->gw[i] = (float) (sweep > 0 ? std::pow (sweep, 1 / (dec * sr)) : 1);
    L->gl[i] = (float) std::cos (p * 1.5707963);
    L->gr[i] = (float) std::sin (p * 1.5707963);
}

void WAEngine::grains (Layer* L)
{
    int i = 0;
    double l = 0, r = 0, z = 0, a = 0, x = 0;
    float* ga = nullptr;
    l = 0;
    r = 0;
    ga = L->ga;
    L->gz += (rand () - L->gz) * 0.4;
    z = L->gz * 3;
    for (i = 0; i < WA_G; i++)
    {
        a = (double) ga[i];
        if (a < 0.0002)
            continue;
        x = std::sin (6.2831853 * (double) L->gp[i]) * a * (1 + (double) L->gq[i] * (z - 1));
        L->gp[i] = (float) ((double) L->gp[i] + (double) L->gf[i]);
        if ((double) L->gp[i] > 1)
            L->gp[i] = (float) ((double) L->gp[i] - 1);
        L->gf[i] = (float) ((double) L->gf[i] * (double) L->gw[i]);
        if ((double) L->gf[i] > 0.45)
            L->gf[i] = (float) 0.45;
        ga[i] = (float) (a * (double) L->gd[i]);
        l += x * (double) L->gl[i];
        r += x * (double) L->gr[i];
    }
    if (L->damp > 0)
    {
        for (i = 0; i < WA_G; i++)
            ga[i] = (float) ((double) ga[i] * this->dmp);
        L->damp -= 1 / (0.35 * this->sr);
    }
    L->tL = l;
    L->tR = r;
}

double WAEngine::degree (double n)
{
    int b = 0, i = 0;
    double x = 0, o = 0, bd = 0, d = 0;
    const double* S = nullptr;
    S = WA_SCALE[this->g.scale];
    x = n - this->g.key;
    o = std::floor (x / 12);
    b = 0;
    bd = 99;
    x -= o * 12;
    for (i = 0; i < 8; i++)
    {
        d = std::abs ((i < 7 ? S[i] : 12) - x);
        if (d < bd - 0.001)
        {
            bd = d;
            b = i;
        }
    }
    return o * 7 + b;
}

double WAEngine::pitchOf (double d)
{
    double o = 0;
    const double* S = nullptr;
    S = WA_SCALE[this->g.scale];
    o = std::floor (d / 7);
    return this->g.key + o * 12 + S[i32 (d - o * 7)];
}

double WAEngine::snap (double n)
{
    return pitchOf (degree (n));
}

void WAEngine::chordOf (double a)
{
    int i = 0;
    double d = 0, r = 0, k = 0, x = 0, t = 0;
    const Chord* Q = nullptr;
    const double* C = nullptr;
    Q = &WA_CHORD[this->g.chord];
    C = Q->v;
    d = degree (a);
    r = pitchOf (d);
    t = pitchOf (d + 2) - r;
    this->cn = Q->n;
    for (i = 0; i < Q->n; i++)
    {
        k = std::fmod (C[i], 7);
        x = pitchOf (d + C[i]) - r;
        if (k == 4)
            x += 7 - std::fmod (x, 12);
        else
        {
            if (k == 1)
                x = t == 3 && Q->n > 4 ? 19 : x - std::fmod (x, 12) + 2;
            else
            {
                if (k == 3 && std::fmod (x, 12) == 6)
                    x -= 1;
                else
                {
                    if (k == 6 && t == 4)
                        x = 14;
                    else
                    {
                        if (k == 6 && std::fmod (x, 12) != 10)
                            x = 19;
                    }
                }
            }
        }
        this->ch[i] = (float) x;
    }
}

double WAEngine::nearest (double n, double a, const float* C, int cn)
{
    int i = 0;
    double b = 0, bd = 0, x = 0, e = 0;
    b = n;
    bd = 99;
    for (i = 0; i < cn; i++)
    {
        x = a + (double) C[i];
        x += 12 * jsround ((n - x) / 12);
        e = std::abs (x - n);
        if (e < bd)
        {
            bd = e;
            b = x;
        }
    }
    return b;
}

void WAEngine::ens (Layer* L, bool ctl, int np, double mul, double det, double vib, double spd)
{
    int v = 0, u = 0, i = 0;
    double sr = 0, l = 0, r = 0, a = 0, d = 0, x = 0, p = 0, q = 0;
    sr = this->sr;
    l = 0;
    r = 0;
    q = 16 / sr;
    for (v = 0; v < WA_V; v++)
    {
        a = (double) L->ve[v];
        if (a < 0.0003)
            continue;
        for (u = 0; u < np; u++)
        {
            i = v * WA_P + u;
            if (ctl)
            {
                L->vp[i] = (float) ((double) L->vp[i] + spd * (0.88 + 0.06 * (i * 7 % 5)) * q);
                if ((double) L->vp[i] >= 1)
                {
                    L->vp[i] = (float) ((double) L->vp[i] - 1);
                }
                L->od[i] = (float) ((double) L->od[i] + (rand () * 14 - (double) L->od[i]) * 0.004);
                L->oi[i] = (float) std::min<double> (0.4, (double) L->sfq[v] * mul / sr * std::pow ((double) 2, (det * WA_DT[u] + vib * std::sin (6.2831853 * (double) L->vp[i]) + (double) L->od[i] * 6) / 1200));
            }
            d = (double) L->oi[i];
            p = (double) L->op[i] + d;
            if (p >= 1)
                p -= 1;
            L->op[i] = (float) p;
            x = 2 * p - 1;
            if (p < d)
            {
                p = p / d;
                x -= p + p - p * p - 1;
            }
            else
            {
                if (p > 1 - d)
                {
                    p = (p - 1) / d;
                    x -= p * p + p + p + 1;
                }
            }
            x *= a;
            l += x * (double) this->pl[u];
            r += x * (double) this->pr[u];
        }
    }
    this->eL = l;
    this->eR = r;
}

void WAEngine::vowel (Layer* L, double a, bool low, double f0, double size)
{
    int i = 0, j = 0;
    double x = 0, u = 0, f = 0, bw = 0;
    const double (*F)[15] = nullptr;
    const double* A = nullptr;
    const double* B = nullptr;
    F = low ? WA_FL : WA_FH;
    x = a * 3.999;
    i = i32 (x);
    u = x - i;
    A = F[i];
    B = F[i + 1];
    for (j = 0; j < 5; j++)
    {
        f = (A[j * 3] + (B[j * 3] - A[j * 3]) * u) * size;
        bw = (A[j * 3 + 2] + (B[j * 3 + 2] - A[j * 3 + 2]) * u) * 1.5;
        if (j == 0 && f < f0)
            f = f0;
        if (j == 1 && f < f0 * 1.7)
            f = f0 * 1.7;
        x = bw / f;
        if (x < 0.02)
            x = 0.02;
        coef (L->k, j * 3, f, x);
        L->k[15 + j] = (float) (x * (A[j * 3 + 1] + (B[j * 3 + 1] - A[j * 3 + 1]) * u));
    }
}

void WAEngine::formant (Layer* L, double l, double r, int n)
{
    double x = 0, y = 0;
    int i = 0;
    float* s = nullptr;
    float* k = nullptr;
    s = L->s;
    k = L->k;
    x = 0;
    y = 0;
    for (i = 0; i < n; i++)
    {
        svf (s, i * 2, l, (double) k[i * 3], (double) k[i * 3 + 1], (double) k[i * 3 + 2]);
        x += this->bp * (double) k[15 + i];
        svf (s, 10 + i * 2, r, (double) k[i * 3], (double) k[i * 3 + 1], (double) k[i * 3 + 2]);
        y += this->bp * (double) k[15 + i];
    }
    L->tL = x;
    L->tR = y;
}

double WAEngine::safe (double x, double a)
{
    bool ok = false;
    double d = 0, t = 0, best = 0, y = 0;
    int i = 0, j = 0;
    best = 1e9;
    y = x;
    chordOf (a);
    for (i = -4; i <= 4; i++)
    {
        t = pitchOf (degree (x) + i);
        ok = true;
        for (j = 0; j < this->cn; j++)
        {
            d = std::fmod (std::fmod (jsround (t - a - (double) this->ch[j]), 12) + 12, 12);
            if ((d == 1 || d == 11) || d == 6)
                ok = false;
        }
        if (ok && std::abs (t - x) < best - 0.01)
        {
            best = std::abs (t - x);
            y = t;
        }
    }
    return best < 1e8 ? y : nearest (x, a, this->ch, this->cn);
}

double WAEngine::low (Layer* L)
{
    int v = 0;
    double f = 0;
    f = 1e9;
    for (v = 0; v < WA_V; v++)
    {
        if ((double) L->ve[v] > 0.02 && (double) L->sfq[v] < f)
            f = (double) L->sfq[v];
    }
    return f > 1e8 ? L->f : f;
}

double WAEngine::pick (Layer* L, int i)
{
    int n = 0, v = 0, a = 0;
    n = 0;
    a = -1;
    for (v = 0; v < WA_V; v++)
    {
        if ((double) L->sg[v] > 0)
            n++;
    }
    if (! (n != 0))
        return 0;
    i = i % n;
    for (v = 0; v < WA_V; v++)
    {
        if ((double) L->sg[v] > 0)
        {
            if (i-- == 0)
                a = v;
        }
    }
    return (double) L->sfq[a];
}

int WAEngine::nn (Layer* L)
{
    int n = 0, v = 0;
    n = 0;
    for (v = 0; v < WA_V; v++)
    {
        if ((double) L->sg[v] > 0)
            n++;
    }
    return n;
}

void WAEngine::tex (Layer* L, bool ctl)
{
    int i = 0, hq = 0;
    double sr = 0, a = 0, b = 0, R = 0, n1 = 0, n2 = 0, l = 0, r = 0, x = 0, u = 0, f = 0, hx = 0, hi = 0, hy = 0, o0 = 0, u2 = 0, u3 = 0;
    float* K6 = nullptr;
    float* s = nullptr;
    float* k = nullptr;
    const double* bo = nullptr;
    std::vector<float>* hb = nullptr;
    K6 = L->k + 6;
    sr = this->sr;
    s = L->s;
    k = L->k;
    a = L->q1;
    b = L->q2;
    R = L->ratio;
    n1 = rand ();
    n2 = rand ();
    switch (L->tex)
    {
        case 0:
            if (ctl)
            {
                f = low (L);
                vowel (L, a, false, f, 1);
                k[20] = (float) (1 - std::exp (-6.2831853 * (900 + f * 2.2) / sr));
                s[24] = (float) ((double) s[24] + (rand () - (double) s[24]) * 0.01);
                s[25] = (float) ((double) s[25] + (rand () - (double) s[25]) * 0.01);
                k[21] = (float) env01 (L);
            }
            ens (L, ctl, 5, 1, 11, 17, 5.3);
            l = this->eL * (1 + (double) s[24] * 2.4);
            r = this->eR * (1 + (double) s[25] * 2.4);
            s[20] = (float) ((double) s[20] + (l - (double) s[20]) * (double) k[20]);
            s[21] = (float) ((double) s[21] + (r - (double) s[21]) * (double) k[20]);
            x = b * b * 0.9 * (double) k[21];
            formant (L, (double) s[20] * (1 - 0.45 * b) + n1 * x, (double) s[21] * (1 - 0.45 * b) + n2 * x, 5);
            s[22] = (float) ((double) s[22] + (n1 - (double) s[22]) * 0.35);
            s[23] = (float) ((double) s[23] + (n2 - (double) s[23]) * 0.35);
            L->tL += (n1 - (double) s[22]) * x * 0.05;
            L->tR += (n2 - (double) s[23]) * x * 0.05;
            return;
        case 1:
            if (ctl)
            {
                f = low (L) * 0.5;
                vowel (L, a, true, f, 1);
                k[20] = (float) (1 - std::exp (-6.2831853 * (700 + f * 3) / sr));
                s[24] = (float) ((double) s[24] + (rand () - (double) s[24]) * 0.01);
                s[25] = (float) ((double) s[25] + (rand () - (double) s[25]) * 0.01);
                k[21] = (float) env01 (L);
                k[22] = (float) (f * 0.5 / sr);
            }
            ens (L, ctl, 4, 0.5, 9, 9, 4.6);
            l = this->eL * (1 + (double) s[24] * 2);
            r = this->eR * (1 + (double) s[25] * 2);
            s[26] = (float) ((double) s[26] + (double) k[22]);
            if ((double) s[26] >= 1)
                s[26] = (float) ((double) s[26] - 1);
            u = 1 - (double) s[26];
            u = u * u * u * 4 - 1;
            x = b * b * 0.8;
            l *= 1 + u * x;
            r *= 1 + u * x;
            u *= b * 0.8 * (double) k[21];
            l += u;
            r += u;
            s[20] = (float) ((double) s[20] + (l - (double) s[20]) * (double) k[20]);
            s[21] = (float) ((double) s[21] + (r - (double) s[21]) * (double) k[20]);
            formant (L, (double) s[20] + n1 * 0.05 * (double) k[21], (double) s[21] + n2 * 0.05 * (double) k[21], 5);
            return;
        case 2:
            if (ctl)
            {
                f = (double) L->sfq[0];
                for (i = 0; i < WA_V; i++)
                {
                    if ((double) L->ve[i] > (double) L->ve[0] + 0.05)
                        f = (double) L->sfq[i];
                }
                r = std::pow ((double) 2, L->shf / 12) * L->bend;
                if (L->keys)
                    f *= 0.5;
                else
                {
                    f /= r;
                    while (f > 140)
                        f *= 0.5;
                    while (f < 65)
                        f *= 2;
                    f *= r;
                }
                while (f > 700)
                    f *= 0.5;
                while (f < 24)
                    f *= 2;
                k[23] = (float) (f / sr);
                x = TAB_THROAT[std::min<int> (5, i32 (a * 6))];
                s[27] = (float) ((double) s[27] + (x - (double) s[27]) * 0.02);
                if ((double) s[27] < 4)
                    s[27] = (float) x;
                u = f * (double) s[27];
                coef (k, 0, u, 0.018);
                k[15] = (float) 0.09;
                coef (k, 3, 420 - 160 * b, 0.35);
                k[16] = (float) 0.3;
                coef (k, 6, u * 2, 0.03);
                k[17] = (float) 0.03;
                coef (k, 9, 2700, 0.12);
                k[18] = (float) (0.025 + 0.05 * b);
                k[21] = (float) env01 (L);
                s[28] = (float) ((double) s[28] + 5.1 * 16 / sr);
                if ((double) s[28] > 1)
                    s[28] = (float) ((double) s[28] - 1);
                k[24] = (float) (1 + 0.12 * std::sin (6.2831853 * (double) s[28]));
            }
            s[26] = (float) ((double) s[26] + (double) k[23]);
            if ((double) s[26] >= 1)
            {
                s[26] = (float) ((double) s[26] - 1);
                s[29] = (float) (1 - (double) s[29]);
                s[30] = (float) (1 + rand () * 0.16 * b);
            }
            u = 1 - (double) s[26];
            x = (u * u * u * u * 5 - 1) * orElse ((double) s[30], 1) * (1 - b * 0.55 * (double) s[29]) + n1 * 0.05 * (1 + b * u * 3);
            x *= (double) k[21];
            formant (L, x, x, 4);
            l = L->tL * (double) k[24];
            L->dl[L->dw] = (float) l;
            r = (double) L->dl[(L->dw - i32 (0.011 * sr)) & 2047];
            L->dw = (L->dw + 1) & 2047;
            L->tL = l + r * 0.35;
            L->tR = l * 0.7 + r * 0.75;
            return;
        case 3:
            if (ctl)
            {
                f = 0;
                for (i = 0; i < WA_V; i++)
                {
                    if ((double) L->sg[i] > 0 && (double) L->sfq[i] > f)
                        f = (double) L->sfq[i];
                }
                if (f == 0)
                    f = orElse ((double) s[31], (double) L->sfq[0]);
                s[31] = (float) f;
                r = std::pow ((double) 2, L->pitch / 12) * L->bend;
                if (L->keys)
                    f *= 2;
                else
                {
                    if (L->solo > 0 && L->pitch != 0)
                    {
                        x = safe (L->solo + L->pitch, L->lr) - L->solo;
                        f = 440 * std::pow ((double) 2, (L->solo - 69) / 12);
                        while (f < 520)
                            f *= 2;
                        while (f > 1250)
                            f *= 0.5;
                        f *= std::pow ((double) 2, x / 12) * L->bend;
                    }
                    else
                    {
                        f /= r;
                        while (f < 520)
                            f *= 2;
                        while (f > 1250)
                            f *= 0.5;
                        f *= r;
                    }
                }
                while (f > 5000)
                    f *= 0.5;
                while (f < 90)
                    f *= 2;
                l = L->keys ? std::max<double> (1700, f * 1.4) : 1700 * std::max<double> (1, r);
                if ((double) s[32] <= 0)
                {
                    s[32] = (float) (0.25 + 1.5 * uni ());
                    x = uni ();
                    s[33] = (float) (x < 0.3 * a ? 12 : x < 0.55 * a ? 7 : x < 0.8 * a ? 2 : 0);
                    if (uni () < 0.3)
                        s[33] = 0;
                }
                s[32] = (float) ((double) s[32] - 16 / sr * (0.4 + a * 2));
                x = f;
                if ((double) s[33] > 2 && a > 0.02)
                {
                    x = 69 + 12 * std::log (f / 440) / LN2_ + (double) s[33];
                    chordOf (L->lr);
                    x = 440 * std::pow ((double) 2, ((L->keys ? x : nearest (x, L->lr, this->ch, this->cn)) - 69) / 12);
                }
                else
                {
                    if ((double) s[33] == 2)
                    {
                        if ((double) s[32] > 0.16)
                            s[32] = (float) 0.16;
                        x = 440 * std::pow ((double) 2, (snap (69 + 12 * std::log (f / 440) / LN2_ + 2) - 69) / 12);
                    }
                }
                if (x > l)
                    x *= 0.5;
                s[34] = (float) ((double) s[34] + (x - (double) s[34]) * ((double) s[34] < 100 ? 1 : 0.016));
                s[28] = (float) ((double) s[28] + 5.7 * 16 / sr);
                if ((double) s[28] > 1)
                    s[28] = (float) ((double) s[28] - 1);
                s[35] = (float) ((double) s[35] + (rand () - (double) s[35]) * 0.02);
                k[23] = (float) ((double) s[34] * std::pow ((double) 2, (std::sin (6.2831853 * (double) s[28]) * 22 + (double) s[35] * 30) / 1200) / sr);
                coef (k, 0, (double) s[34], 0.5);
                k[15] = (float) 0.8;
                coef (k, 3, 2500, 0.18);
                k[16] = (float) 0.12;
                coef (k, 6, 3600, 0.15);
                k[17] = (float) 0.07;
                k[21] = (float) env01 (L);
                k[25] = (float) i32 ((0.021 + 0.018 * b) * sr);
                if ((double) k[25] > 2040)
                    k[25] = (float) 2040;
            }
            s[26] = (float) ((double) s[26] + (double) k[23]);
            if ((double) s[26] >= 1)
                s[26] = (float) ((double) s[26] - 1);
            u = (double) s[26];
            x = std::sin (6.2831853 * u) + 0.5 * std::sin (12.5663706 * u) + 0.28 * std::sin (18.8495559 * u) + 0.16 * std::sin (25.1327412 * u) + n1 * 0.08;
            x *= (double) k[21];
            formant (L, x, x, 3);
            l = L->tL;
            s[36] = (float) ((double) s[36] + (l - (double) s[36]) * 0.12);
            l += ((double) s[36] - l) * b * 0.8;
            x = (double) L->dl[i32 (L->dw - (double) k[25]) & 2047];
            u = (double) L->dl[(L->dw - i32 ((double) k[25] * 0.63)) & 2047];
            L->dl[L->dw] = (float) (l + x * 0.62 * b);
            L->dw = (L->dw + 1) & 2047;
            L->tL = l * (1 - 0.7 * b) + x * b * 0.8;
            L->tR = l * (1 - 0.7 * b) + u * b * 0.8;
            return;
        case 4:
            if (ctl)
            {
                x = this->bt / TAB_BREATH[std::min<int> (6, i32 (a * 7))];
                if (! this->playing && this->held == 0)
                    x = this->clock / sr / 4;
                x -= std::floor (x);
                if (x < 0.42)
                {
                    u = x / 0.42;
                    k[30] = (float) std::pow (std::sin (3.14159265 * std::pow (u, 0.8)), 1.4);
                    k[31] = 0;
                    f = 1 + 0.35 * u;
                }
                else
                {
                    if (x > 0.5 && x < 0.97)
                    {
                        u = (x - 0.5) / 0.47;
                        k[30] = (float) (std::pow (std::sin (3.14159265 * std::pow (u, 0.55)), 1.2) * 1.1);
                        k[31] = (float) 1;
                        f = 1 - 0.3 * u;
                    }
                    else
                    {
                        k[30] = 0;
                        f = 1;
                    }
                }
                x = (double) k[31];
                coef (k, 0, (x != 0 ? 560 : 1150) * f, 0.4);
                k[15] = (float) (x != 0 ? 0.32 : 0.17);
                coef (k, 3, (x != 0 ? 1450 : 2350) * f, 0.24);
                k[16] = (float) 0.16;
                coef (k, 6, (x != 0 ? 2700 : 4300) * f, 0.25);
                k[17] = (float) (x != 0 ? 0.07 : 0.16);
                coef (k, 9, 7200, 0.6);
                k[18] = (float) (x != 0 ? 0.03 : 0.1);
                f = std::pow ((double) 2, L->shf / 12) * L->bend;
                k[23] = (float) ((double) L->sfq[0] / sr / f);
                if ((double) k[23] * sr > 330)
                    k[23] = (float) ((double) k[23] * 0.5);
                k[23] = (float) std::min<double> (0.2, (double) k[23] * f);
                s[24] = (float) ((double) s[24] + (rand () - (double) s[24]) * 0.03);
            }
            s[27] = (float) ((double) s[27] + ((double) k[30] - (double) s[27]) * 0.002);
            s[26] = (float) ((double) s[26] + (double) k[23]);
            if ((double) s[26] >= 1)
                s[26] = (float) ((double) s[26] - 1);
            u = 1 - (double) s[26];
            x = (u * u * u * 4 - 1) * b * (double) k[31] * 0.9;
            u = (double) s[27] * (1 + (double) s[24]);
            formant (L, (n1 + x) * u, (n2 + x) * u, 4);
            return;
        case 5:
            if (ctl)
            {
                for (i = 0; i < 2; i++)
                {
                    x = 40 + i * 12;
                    s[i32 (x)] = (float) ((double) s[i32 (x)] - 16 / sr);
                    if ((double) s[i32 (x)] <= 0)
                    {
                        u = uni ();
                        s[i32 (x + 7)] = (float) uni ();
                        s[i32 (x)] = (float) (0.07 + 0.13 * uni ());
                        if (u < 0.3 * (1 - a))
                        {
                            s[i32 (x)] = (float) (0.25 + uni () * 0.9);
                            s[i32 (x + 1)] = 0;
                        }
                        else
                            s[i32 (x + 1)] = (float) (0.45 + 0.55 * uni ());
                        s[i32 (x + 2)] = (float) (uni () < 0.34 ? 1 : 0);
                        s[i32 (x + 3)] = (float) uni ();
                    }
                    s[i32 (x + 4)] = (float) ((double) s[i32 (x + 4)] + ((double) s[i32 (x + 1)] - (double) s[i32 (x + 4)]) * 0.03);
                    s[i32 (x + 5)] = (float) ((double) s[i32 (x + 5)] + ((double) s[i32 (x + 2)] * (double) s[i32 (x + 1)] - (double) s[i32 (x + 5)]) * 0.05);
                    s[i32 (x + 6)] = (float) ((double) s[i32 (x + 6)] + ((double) s[i32 (x + 3)] - (double) s[i32 (x + 6)]) * 0.02);
                    u = (double) s[i32 (x + 6)];
                    f = i * 9;
                    coef (k, i32 (f), 330 + 620 * u, 0.22);
                    coef (k, i32 (f + 3), 2300 - 1300 * std::abs (u - 0.35), 0.13);
                    coef (k, i32 (f + 6), 2900 + 500 * (double) s[i32 (x + 7)], 0.12);
                }
            }
            for (i = 0; i < 2; i++)
            {
                x = 40 + i * 12;
                f = i * 9;
                u = (i != 0 ? n2 : n1) * (double) s[i32 (x + 4)];
                l = 0;
                svf (s, i * 6, u, (double) k[i32 (f)], (double) k[i32 (f + 1)], (double) k[i32 (f + 2)]);
                l += this->bp * 0.13;
                svf (s, i * 6 + 2, u, (double) k[i32 (f + 3)], (double) k[i32 (f + 4)], (double) k[i32 (f + 5)]);
                l += this->bp * 0.13;
                svf (s, i * 6 + 4, u, (double) k[i32 (f + 6)], (double) k[i32 (f + 7)], (double) k[i32 (f + 8)]);
                l += this->bp * 0.07;
                u = i != 0 ? n2 : n1;
                s[12 + i] = (float) ((double) s[12 + i] + (u - (double) s[12 + i]) * 0.5);
                s[14 + i] = (float) ((double) s[14 + i] + ((double) s[12 + i] - (double) s[14 + i]) * 0.5);
                l += (u - (double) s[12 + i] - ((double) s[12 + i] - (double) s[14 + i]) * 0.6) * (double) s[i32 (x + 5)] * (0.03 + 0.3 * b);
                if (i != 0)
                    r = l;
                else
                    x = l;
                if (! (i != 0))
                    this->wx = l;
            }
            L->dl[L->dw] = (float) (this->wx + r);
            u = (double) L->dl[(L->dw - 1900) & 2047] * a * 0.6;
            f = (double) L->dl[(L->dw - 1307) & 2047] * a * 0.6;
            L->dw = (L->dw + 1) & 2047;
            L->tL = this->wx + r * 0.25 + u;
            L->tR = r + this->wx * 0.25 + f;
            return;
        case 6:
        case 7:
            if (ctl)
            {
                f = low (L);
                u = L->tex == 7 ? 1 : 0;
                if (u != 0)
                    f *= 0.5;
                bo = WA_BODY[i32 (u)];
                for (i = 0; i < 4; i++)
                {
                    l = bo[i * 3 + 2] / bo[i * 3];
                    coef (k, i * 3, bo[i * 3], l);
                    k[15 + i] = (float) (l * bo[i * 3 + 1]);
                }
                k[20] = (float) (1 - std::exp (-6.2831853 * std::min<double> (sr * 0.3, (500 + f * 1.2) * std::pow ((double) (u != 0 ? 12 : 16), a)) / sr));
                k[21] = (float) env01 (L);
                k[22] = (float) (0.02 + 0.07 * a);
                for (i = 0; i < 2; i++)
                {
                    s[28 + i] = (float) ((double) s[28 + i] + (10.5 + i * 1.3 + 3 * (double) s[30 + i]) * 16 / sr);
                    if ((double) s[28 + i] >= 1)
                    {
                        s[28 + i] = (float) ((double) s[28 + i] - 1);
                        s[30 + i] = (float) rand ();
                    }
                    l = std::abs (1 - 2 * (double) s[28 + i]);
                    k[24 + i] = (float) (1 - b * (1 - l * (0.8 + 0.4 * (double) s[30 + i])));
                }
                s[24] = (float) ((double) s[24] + (rand () - (double) s[24]) * 0.012);
                s[25] = (float) ((double) s[25] + (rand () - (double) s[25]) * 0.012);
            }
            ens (L, ctl, 5, L->tex == 7 ? 0.5 : 1, L->tex == 7 ? 8 : 10, 13 * (1 - b * 0.7), 5.6);
            s[32] = (float) ((double) s[32] + ((double) k[24] - (double) s[32]) * 0.006);
            s[33] = (float) ((double) s[33] + ((double) k[25] - (double) s[33]) * 0.006);
            l = (this->eL + n1 * (double) k[22] * (double) k[21] * (1 + b)) * (1 + (double) s[24] * 1.8) * (double) s[32];
            r = (this->eR + n2 * (double) k[22] * (double) k[21] * (1 + b)) * (1 + (double) s[25] * 1.8) * (double) s[33];
            s[20] = (float) ((double) s[20] + (l - (double) s[20]) * (double) k[20]);
            s[21] = (float) ((double) s[21] + (r - (double) s[21]) * (double) k[20]);
            s[22] = (float) ((double) s[22] + ((double) s[20] - (double) s[22]) * (double) k[20]);
            s[23] = (float) ((double) s[23] + ((double) s[21] - (double) s[23]) * (double) k[20]);
            formant (L, (double) s[22], (double) s[23], 4);
            L->tL = L->tL * 0.7 + (double) s[22] * 0.3;
            L->tR = L->tR * 0.7 + (double) s[23] * 0.3;
            return;
        case 8:
            harp (L, ctl);
            return;
        case 9:
            if (ctl)
            {
                u = std::floor (this->bt * 4 + 0.0001);
                i = i32 (std::fmod (std::fmod (u, 16) + 16, 16));
                if (u != L->step && (this->playing || this->held > 0))
                {
                    L->step = u;
                    if (WA_HIT[i] > 0.98 - a * 0.9)
                    {
                        {
                            const double t3 = 0.45 * WA_HIT[i];
                            s[0] = (float) (0.55 + t3 * (0.85 + 0.15 * uni ()));
                        }
                        s[1] = 0;
                        s[2] = (float) (double) s[0];
                        s[3] = (float) (double) s[0];
                        s[9] = (float) (rand () * 0.3);
                    }
                }
                r = std::pow ((double) 2, L->shf / 12) * L->bend;
                f = L->f / r;
                while (f > 78)
                    f *= 0.5;
                while (f < 39)
                    f *= 2;
                f = std::max<double> (18, f * r);
                k[0] = (float) (f * (1 + 0.9 * b) / sr);
                k[1] = (float) std::exp (-1 / ((0.3 - 0.2 * b) * sr));
                k[2] = (float) std::exp (-1 / ((0.03 + 0.03 * (1 - b)) * sr));
                k[3] = (float) std::exp (-1 / (0.1 * sr));
                coef (k, 6, 340 + 900 * b, 0.5);
            }
            s[0] = (float) ((double) s[0] * (double) k[1]);
            s[2] = (float) ((double) s[2] * (double) k[2]);
            s[3] = (float) ((double) s[3] * (double) k[3]);
            s[4] = (float) ((double) s[4] + (double) k[0] * (1 + 1.3 * (double) s[2] * (double) s[2]));
            if ((double) s[4] >= 1)
                s[4] = (float) ((double) s[4] - 1);
            s[5] = (float) ((double) s[5] + (double) k[0] * 1.594 * (1 + 0.6 * (double) s[2]));
            if ((double) s[5] >= 1)
                s[5] = (float) ((double) s[5] - 1);
            s[8] = (float) ((double) s[8] + (double) k[0] * 2.136);
            if ((double) s[8] >= 1)
                s[8] = (float) ((double) s[8] - 1);
            x = std::sin (6.2831853 * (double) s[4]) * (double) s[0] + (std::sin (6.2831853 * (double) s[5]) * 0.45 + std::sin (6.2831853 * (double) s[8]) * 0.28 * (0.5 + b)) * (double) s[3];
            svf (s, 10, n1 * (double) s[2], (double) k[6], (double) k[7], (double) k[8]);
            u = this->bp * (0.9 + 1.1 * b);
            L->tL = x + u * (1 - (double) s[9]);
            L->tR = x + u * (1 + (double) s[9]);
            return;
        case 10:
            if (ctl)
            {
                u = (0.3 + 3 * a) * 16 / sr * 6;
                if (uni () < u * 0.25)
                    s[10] = (float) rand ();
                if (uni () < u * 0.25)
                    s[11] = (float) rand ();
                s[12] = (float) ((double) s[12] + ((double) s[10] - (double) s[12]) * u);
                s[13] = (float) ((double) s[13] + ((double) s[11] - (double) s[13]) * u);
                s[14] = (float) ((double) s[14] + ((double) s[12] - (double) s[14]) * u);
                s[15] = (float) ((double) s[15] + ((double) s[13] - (double) s[15]) * u);
                x = 0.9 * std::pow (0.02, b);
                u = std::min<double> (1, b * 2.2);
                for (i = 0; i < 2; i++)
                {
                    f = 69 + 12 * std::log ((i != 0 ? 620 : 480) * R * std::pow ((double) 2, (double) s[14 + i] * (0.4 + 2 * a)) / 440) / LN2_;
                    if (u > 0)
                    {
                        chordOf (L->lr);
                        l = nearest (f, L->lr, this->ch, this->cn);
                        s[16 + i] = (float) ((double) s[16 + i] + (l - (double) s[16 + i]) * ((double) s[16 + i] == 0 ? 1 : 0.004));
                        f += ((double) s[16 + i] - f) * u;
                    }
                    coef (k, i * 3, 440 * std::pow ((double) 2, (f - 69) / 12), x);
                }
                k[6] = (float) (std::sqrt (x) * std::max<double> (0.1, 1 + (double) s[14] * 1.4 * a));
                k[7] = (float) (std::sqrt (x) * std::max<double> (0.1, 1 + (double) s[15] * 1.4 * a));
            }
            s[4] = (float) ((double) s[4] + (n1 - (double) s[4]) * 0.3);
            s[5] = (float) ((double) s[5] + (n2 - (double) s[5]) * 0.3);
            svf (s, 0, (double) s[4], (double) k[0], (double) k[1], (double) k[2]);
            l = this->bp * (double) k[6];
            svf (s, 2, (double) s[5], (double) k[3], (double) k[4], (double) k[5]);
            r = this->bp * (double) k[7];
            L->tL = l + r * 0.35 + (double) s[4] * 0.02;
            L->tR = r + l * 0.35 + (double) s[5] * 0.02;
            return;
        case 11:
            if (ctl)
            {
                k[0] = (float) (10 * std::pow ((double) 60, a) / sr);
                k[1] = (float) (0.03 + 0.2 * a * a);
            }
            grains (L);
            if (uni () < (double) k[0])
            {
                u = uni ();
                if (uni () < b * 0.75)
                {
                    {
                        const double t4 = 0.08 + 0.45 * std::pow (uni (), (double) 3);
                        spawn (L, (500 + 1500 * u) * R, t4, 0.012 + 0.03 * uni (), 1.5, 0);
                    }
                }
                else
                {
                    {
                        const double t5 = 0.1 + 0.8 * std::pow (uni (), (double) 3);
                        spawn (L, (700 + 3600 * u * u) * R, t5, 0.0015 + 0.004 * uni (), 0.6, 0.85);
                    }
                }
            }
            s[0] = (float) ((double) s[0] + (n1 - (double) s[0]) * 0.5);
            s[1] = (float) ((double) s[1] + (n2 - (double) s[1]) * 0.5);
            s[2] = (float) ((double) s[2] + ((double) s[0] - (double) s[2]) * 0.12);
            s[3] = (float) ((double) s[3] + ((double) s[1] - (double) s[3]) * 0.12);
            L->tL += ((double) s[0] - (double) s[2]) * (double) k[1];
            L->tR += ((double) s[1] - (double) s[3]) * (double) k[1];
            return;
        case 12:
            if (ctl)
            {
                k[0] = (float) (a > 0.01 ? 0.7 * std::pow ((double) 22, a) * 16 / sr : 0);
                k[1] = (float) (b > 0.01 ? 0.12 * std::pow ((double) 14, b) * 16 / sr : 0);
                if (uni () < (double) k[0] && nn (L) > 0)
                {
                    f = pick (L, i32 (uni () * 6));
                    u = std::pow ((double) 2, L->shf / 12) * L->bend;
                    f /= u;
                    while (f < 1050)
                        f *= 2;
                    f = std::max<double> (150, f * u);
                    while (f > 7000)
                        f *= 0.5;
                    if (uni () < 0.4)
                        f *= 2;
                    {
                        const double t6 = 0.3 * uni ();
                        u = 0.1 + t6 * uni ();
                    }
                    r = uni ();
                    pluck (L, f, u, 0.5 + 0.7 * uni (), r);
                    pluck (L, f * 2.756, u * 0.35, 0.22, r);
                    pluck (L, f * 5.404, u * 0.12, 0.08, r);
                }
                if (uni () < (double) k[1])
                {
                    s[0] = (float) (3 + i32 (uni () * 9));
                    if (uni () < 0.55)
                    {
                        u = uni ();
                        spawn (L, 2600 + 2400 * u, 0.5, 0.05 + 0.07 * u, 0.12, 0);
                        spawn (L, 900 + 500 * u, 0.4, 0.16, 0.3, 0);
                    }
                }
                if ((double) s[0] > 0 && uni () < 0.02)
                {
                    s[0]--;
                    {
                        const double t7 = 900 + 5000 * uni ();
                        const double t8 = 0.3 + 0.6 * uni () * b;
                        spawn (L, t7, t8, 0.0015 + 0.006 * uni (), 0.5, 0.8);
                    }
                }
            }
            grains (L);
            return;
        case 13:
            if (ctl)
            {
                s[8] = (float) ((double) s[8] + (uni () - (double) s[8]) * 0.006);
                k[0] = (float) (5 * std::pow ((double) 60, a) / sr * std::max<double> (0.1, ((double) s[8] - 0.3) * 4));
                if (uni () < 0.01)
                    s[10] = (float) uni ();
                s[9] = (float) ((double) s[9] + ((double) s[10] - (double) s[9]) * 0.03);
                k[2] = (float) std::min<double> (0.6, 0.03 * R);
                k[3] = (float) std::min<double> (0.6, 0.05 * R);
                k[1] = (float) (b * b * (0.35 + 1.1 * (double) s[9]) * 0.6);
            }
            grains (L);
            if (uni () < (double) k[0])
            {
                u = uni ();
                {
                    const double t9 = 3800 * uni ();
                    const double t10 = (450 + t9 * uni ()) * R;
                    const double t11 = 0.006 * uni ();
                    spawn (L, t10, 0.12 + 1.0 * u * u * u, 0.0006 + t11 * uni (), 0.5, 0.8);
                }
            }
            s[0] = (float) ((double) s[0] + (n1 - (double) s[0]) * (double) k[2]);
            s[1] = (float) ((double) s[1] + (n2 - (double) s[1]) * (double) k[2]);
            s[2] = (float) ((double) s[2] + ((double) s[0] - (double) s[2]) * (double) k[3]);
            s[3] = (float) ((double) s[3] + ((double) s[1] - (double) s[3]) * (double) k[3]);
            L->tL += ((double) s[2] * 6 + (double) s[0] * 0.8) * (double) k[1] + n1 * 0.012;
            L->tR += ((double) s[3] * 6 + (double) s[1] * 0.8) * (double) k[1] + n2 * 0.012;
            return;
        case 15:
            if (ctl)
            {
                play (L, 0.45);
                f = 0;
                for (i = 0; i < WA_V; i++)
                {
                    if ((double) L->ve[i] > 0.0003)
                    {
                        if ((double) L->ve[i] * (double) L->wv[i] > 0.05 && (double) L->sfq[i] > f)
                            f = (double) L->sfq[i];
                        u = (double) L->age[i];
                        L->vp[i] = (float) ((double) L->vp[i] + (5.5 + 0.13 * i) * 16 / sr);
                        if ((double) L->vp[i] >= 1)
                            L->vp[i] = (float) ((double) L->vp[i] - 1);
                        L->od[i] = (float) ((double) L->od[i] + (rand () * 12 - (double) L->od[i]) * 0.006);
                        x = u < 0.16 ? 0 : std::min<double> (1, (u - 0.16) / 0.4) * 19 * std::sin (6.2831853 * (double) L->vp[i]);
                        L->oi[i] = (float) std::min<double> (0.4, (double) L->fq[i] / sr * std::pow ((double) 2, (x + (double) L->od[i] * 5 - 70 * std::exp (-u / 0.03)) / 1200));
                    }
                }
                bo = WA_BODY[0];
                for (i = 0; i < 4; i++)
                {
                    l = bo[i * 3 + 2] / bo[i * 3] * 0.8;
                    coef (k, i * 3, bo[i * 3] * 0.97, l);
                    k[15 + i] = (float) (l * bo[i * 3 + 1]);
                }
                k[20] = (float) (1 - std::exp (-6.2831853 * std::min<double> (sr * 0.3, (900 + f * 1.6) * std::pow ((double) 9, a)) / sr));
                k[22] = (float) (0.05 + 0.22 * a);
                chordOf (L->lr > 0 ? L->lr : 57);
                for (i = 0; i < 5; i++)
                {
                    u = (L->lr > 0 ? L->lr : 57) + (double) this->ch[i % this->cn] + 12 * i32 ((double) i / this->cn) + L->shf;
                    while (u < 62)
                        u += 12;
                    while (u > 88)
                        u -= 12;
                    u = sr / (440 * std::pow ((double) 2, (u - 69) / 12)) - 0.7;
                    L->sf5[i] = (float) ((double) L->sf5[i] + (u - (double) L->sf5[i]) * ((double) L->sf5[i] == 0 ? 1 : 0.01));
                }
                s[24] = (float) ((double) s[24] + (rand () - (double) s[24]) * 0.02);
            }
            x = 0;
            u = 0;
            for (i = 0; i < WA_V; i++)
            {
                f = (double) L->ve[i] * (double) L->wv[i];
                if (f < 0.0003)
                    continue;
                l = (double) L->op[i] + (double) L->oi[i];
                if (l >= 1)
                    l -= 1;
                L->op[i] = (float) l;
                x += saw (l, (double) L->oi[i]) * f;
                u += f;
            }
            x = (x + n1 * u * (double) k[22] * (0.4 + x * x * 0.5)) * (1 + (double) s[24]);
            s[20] = (float) ((double) s[20] + (x - (double) s[20]) * (double) k[20]);
            s[21] = (float) ((double) s[21] + ((double) s[20] - (double) s[21]) * (double) k[20]);
            formant (L, (double) s[21], (double) s[21], 4);
            x = L->tL * 1.5 + (double) s[21] * 0.14;
            l = r = 0;
            f = (int) L->hs[0].size() - 1;
            for (i = 0; i < 5; i++)
            {
                hb = &L->hs[i];
                hq = L->hw[i];
                hx = hq - (double) L->sf5[i];
                hi = std::floor (hx);
                hx -= hi;
                hy = (double) (*hb)[(size_t) (i32 (hi) & i32 (f))] * (1 - hx) + (double) (*hb)[(size_t) (i32 (hi + 1) & i32 (f))] * hx;
                s[30 + i] = (float) ((double) s[30 + i] + (hy - (double) s[30 + i]) * 0.72);
                (*hb)[(size_t) (hq)] = (float) (x * 0.06 + (double) s[30 + i] * 0.9965);
                L->hw[i] = (hq + 1) & i32 (f);
                if ((i & 1) != 0)
                    l += hy;
                else
                    r += hy;
            }
            u = b * b * 1.1 + b * 0.25;
            s[36] = (float) ((double) s[36] + (l - (double) s[36]) * 0.02);
            s[37] = (float) ((double) s[37] + (r - (double) s[37]) * 0.02);
            L->tL = x + (l - (double) s[36]) * u;
            L->tR = x + (r - (double) s[37]) * u;
            return;
        case 16:
            if (ctl)
            {
                play (L, 0, b);
                f = 0;
                for (i = 0; i < WA_V; i++)
                {
                    if ((double) L->ve[i] > 0.0003)
                    {
                        if ((double) L->ve[i] * (double) L->wv[i] > 0.05)
                            f = std::max<double> (f, (double) L->sfq[i]);
                        L->vp[i] = (float) ((double) L->vp[i] + 4.9 * 16 / sr);
                        if ((double) L->vp[i] >= 1)
                            L->vp[i] = (float) ((double) L->vp[i] - 1);
                        u = (double) L->age[i];
                        k[40 + i] = (float) (1 + std::min<double> (1, std::max<double> (0, u - 0.25) * 2.5) * 0.13 * std::sin (6.2831853 * (double) L->vp[i]));
                        L->oi[i] = (float) std::min<double> (0.4, (double) L->fq[i] / sr * std::pow ((double) 2, (((double) k[40 + i] - 1) * 60 - 45 * std::exp (-u / 0.02)) / 1200));
                        k[46 + i] = (float) std::exp (-u / 0.035);
                    }
                }
                if (f > 0)
                {
                    coef (k, 0, f, 0.05);
                    coef (k, 3, f * 2, 0.08);
                    coef (k, 6, 3600, 0.9);
                }
            }
            x = 0;
            u = 0;
            for (i = 0; i < WA_V; i++)
            {
                f = (double) L->ve[i] * (double) L->wv[i];
                if (f < 0.0003)
                    continue;
                l = (double) L->op[i] + (double) L->oi[i];
                if (l >= 1)
                    l -= 1;
                L->op[i] = (float) l;
                l = std::sin (6.2831853 * l);
                r = 2 * l * l - 1;
                f *= (double) k[40 + i];
                x += (l + r * (0.1 + 0.16 * f) + l * (3 - 4 * l * l) * (0.1 + 0.12 * f)) * f;
                u += f * (1 + 2.2 * (double) k[46 + i]);
            }
            l = n1 * u * (0.05 + a * a * 1.2 + a * 0.2);
            svf (s, 0, l, (double) k[0], (double) k[1], (double) k[2]);
            r = this->bp * 0.22;
            svf (s, 2, l, (double) k[3], (double) k[4], (double) k[5]);
            r += this->bp * 0.12;
            svf (s, 4, l, (double) k[6], (double) k[7], (double) k[8]);
            r += this->bp * 0.1;
            x = x * (1 - 0.35 * a) + r;
            L->dl[L->dw] = (float) r;
            r = (double) L->dl[(L->dw - 400) & 2047];
            L->dw = (L->dw + 1) & 2047;
            L->tL = x + r * 0.3;
            L->tR = x - r * 0.3;
            return;
        case 17:
            if (ctl)
            {
                play (L, 1);
                f = low (L) * 0.5;
                u = 9;
                for (i = 0; i < WA_V; i++)
                {
                    if ((double) L->sg[i] > 0 && (double) L->age[i] < u)
                        u = (double) L->age[i];
                }
                x = 1 - std::exp (-u / (0.05 + b * b * 2.6));
                if (b < 0.02)
                    x = 1;
                s[30] = (float) ((double) s[30] + (x - (double) s[30]) * (x < (double) s[30] ? 0.05 : 0.2));
                u = env01 (L);
                k[21] = (float) u;
                x = u * u * (0.12 + 0.88 * (double) s[30]);
                coef (k, 6, std::min<double> (sr * 0.4, 180 + f * 1.4 + (300 + f * 9) * x * std::pow ((double) 6, a) * 0.5), 1.1);
                coef (k, 9, 430, 0.55);
                coef (k, 12, 1250, 0.7);
                k[20] = (float) (0.35 + 0.65 * (double) s[30]);
                if (b < 0.02)
                    k[20] = (float) 1;
                k[22] = (float) (1 + a * a * 6 * x);
            }
            ens (L, ctl, 3, 0.5, 7, 6, 4.7);
            l = std::tanh (lp4 (s, 0, this->eL + n1 * 0.02 * (double) k[21], K6) * (double) k[22] * 0.8) * (double) k[20];
            r = std::tanh (lp4 (s, 4, this->eR + n2 * 0.02 * (double) k[21], K6) * (double) k[22] * 0.8) * (double) k[20];
            svf (s, 8, l, (double) k[9], (double) k[10], (double) k[11]);
            x = this->bp * 0.5;
            svf (s, 10, l, (double) k[12], (double) k[13], (double) k[14]);
            L->tL = l * 0.6 + x + this->bp * 0.3;
            svf (s, 12, r, (double) k[9], (double) k[10], (double) k[11]);
            x = this->bp * 0.5;
            svf (s, 14, r, (double) k[12], (double) k[13], (double) k[14]);
            L->tR = r * 0.6 + x + this->bp * 0.3;
            return;
        case 18:
            if (ctl)
            {
                play (L, 0, 0.55);
                for (i = 0; i < WA_V; i++)
                {
                    if ((double) L->ve[i] > 0.0003)
                        L->oi[i] = (float) std::min<double> (0.4, (double) L->fq[i] / sr);
                }
                x = (double) L->sfq[0];
                if (L->keys)
                    x = low (L);
                else
                    x = 440 * std::pow ((double) 2, ((L->lr > 0 ? L->lr : 57) + L->shf - 69) / 12) * L->bend;
                if (x > 0)
                    k[30] = (float) ((double) k[30] + (x - (double) k[30]) * ((double) k[30] == 0 ? 1 : 0.01));
                k[31] = (float) ((double) k[30] * 0.5 / sr);
                k[32] = (float) ((double) k[30] * 0.2508 / sr);
                k[33] = (float) ((double) k[30] * 0.7507 / sr);
                k[21] = (float) env01 (L);
                coef (k, 0, 780, 0.5);
                coef (k, 3, 1500 + 500 * b, 0.3);
                coef (k, 6, 3100, 0.35);
                k[20] = (float) (1 - std::exp (-6.2831853 * (1700 * std::pow ((double) 5, b)) / sr));
                coef (k, 9, 460, 0.7);
                coef (k, 12, 1100, 0.6);
            }
            x = 0;
            for (i = 0; i < WA_V; i++)
            {
                f = (double) L->ve[i] * (double) L->wv[i];
                if (f < 0.0003)
                    continue;
                f = std::min<double> (0.6, f * 1.3);
                l = (double) L->op[i] + (double) L->oi[i];
                if (l >= 1)
                    l -= 1;
                L->op[i] = (float) l;
                r = l + 0.18;
                if (r >= 1)
                    r -= 1;
                x += (saw (l, (double) L->oi[i]) - saw (r, (double) L->oi[i])) * f;
            }
            s[20] = (float) ((double) s[20] + (x - (double) s[20]) * (double) k[20]);
            x = (double) s[20] * 0.45;
            svf (s, 0, (double) s[20], (double) k[0], (double) k[1], (double) k[2]);
            x += this->bp * 0.4;
            svf (s, 2, (double) s[20], (double) k[3], (double) k[4], (double) k[5]);
            x += this->bp * 0.4;
            svf (s, 4, (double) s[20], (double) k[6], (double) k[7], (double) k[8]);
            x += this->bp * 0.25 * (0.3 + b);
            u = 0;
            for (i = 0; i < 3; i++)
            {
                l = (double) s[40 + i] + (double) k[31 + i];
                if (l >= 1)
                    l -= 1;
                s[40 + i] = (float) l;
                r = l + 0.3;
                if (r >= 1)
                    r -= 1;
                u += (saw (l, (double) k[31 + i]) - saw (r, (double) k[31 + i])) * (i == 2 ? 0.55 : 1);
            }
            u *= (double) k[21];
            s[21] = (float) ((double) s[21] + (u - (double) s[21]) * (double) k[20] * 0.5);
            u = (double) s[21] * 0.5;
            svf (s, 6, (double) s[21], (double) k[9], (double) k[10], (double) k[11]);
            u += this->bp * 0.5;
            svf (s, 8, (double) s[21], (double) k[12], (double) k[13], (double) k[14]);
            u += this->bp * 0.35;
            u *= a * 1.1;
            L->dl[L->dw] = (float) u;
            r = (double) L->dl[(L->dw - i32 (0.009 * sr)) & 2047];
            L->dw = (L->dw + 1) & 2047;
            L->tL = x + u;
            L->tR = x + r;
            return;
        case 19:
            if (ctl)
            {
                for (i = 0; i < WA_V; i++)
                {
                    if (onset (L, i))
                        bell (L, (double) L->sfq[i], std::max<double> (0.3, (double) L->sg[i] / 0.7), a, b);
                }
                if (L->keys && nn (L) == 0)
                {
                    x = std::exp (-16 / (sr * (0.12 + L->rel * 1.3)));
                    for (i = 0; i < 64; i++)
                    {
                        L->bx[i] = (float) ((double) L->bx[i] * x);
                        L->by[i] = (float) ((double) L->by[i] * x);
                    }
                }
                for (i = 0; i < 8; i++)
                {
                    if ((double) L->bl8[i] > 0)
                        L->bl8[i] = (float) ((double) L->bl8[i] - 16);
                }
                i = (L->cnt >> 4) & 63;
                if (std::abs ((double) L->bx[i]) + std::abs ((double) L->by[i]) < 1e-5)
                    L->bd[i] = 0;
                coef (k, 0, 1800 + 3500 * b, 0.6);
                s[3] = (float) ((double) s[3] * std::exp (-16 / (0.006 * sr)));
            }
            ring (L);
            l = this->eL;
            r = this->eR;
            svf (s, 0, n1 * (double) s[3], (double) k[0], (double) k[1], (double) k[2]);
            L->tL = l + this->bp;
            L->tR = r + this->bp;
            return;
        case 20:
            if (ctl)
            {
                if (L->lr != L->hr1 && ! L->keys)
                {
                    chordOf (L->lr);
                    for (i = 0; i < WA_HV; i++)
                    {
                        if ((double) L->ht[i] > 0 && L->hr1 > 0)
                        {
                            u = nearest ((double) L->hn0[i], L->lr, this->ch, this->cn);
                            if (std::abs (u - (double) L->hn0[i]) > 0.3)
                                mute (L, i, 0.35);
                        }
                    }
                    L->hr1 = L->lr;
                }
                if (L->keys && nn (L) == 0)
                {
                    for (i = 0; i < WA_HV; i++)
                    {
                        if ((double) L->ht[i] > 0 && ! (L->hdm[i] != 0))
                            mute (L, i, 0.1 + L->rel * 1.6);
                    }
                }
                for (i = 0; i < WA_V; i++)
                {
                    if (onset (L, i))
                    {
                        u = std::max<double> (0.25, (double) L->sg[i] / 0.7);
                        string (L, (double) L->sn[i], u, 0, a, 0.13 + 0.05 * (1 - a));
                        if (b > 0.02)
                            string (L, (double) L->sn[i] + 0.02 + b * b * 0.16, u * 0.8, 0.0015 * sr, a, 0.13);
                        s[70] = (float) (u * (0.2 + 0.5 * a));
                    }
                }
            }
            strings (L, ctl);
            s[70] = (float) ((double) s[70] * 0.9965);
            svf (s, 60, n1 * (double) s[70], 0.9, 0.05, 0.003);
            L->tL += this->bp * 0.5;
            L->tR += this->bp * 0.5;
            return;
        case 21:
            if (ctl)
            {
                play (L, 1);
                for (i = 0; i < WA_V; i++)
                {
                    if ((double) L->ve[i] > 0.0003)
                    {
                        L->oi[i] = (float) ((double) L->fq[i] / sr);
                        s[50 + i] = (float) ((double) s[50 + i] + (rand () - (double) s[50 + i]) * 0.03);
                        k[40 + i] = (float) (1 + (double) s[50 + i] * b * 3);
                    }
                }
                k[21] = (float) env01 (L);
                coef (k, 0, std::max<double> (200, low (L) * 3), 0.25);
            }
            l = r = 0;
            for (i = 0; i < WA_V; i++)
            {
                f = (double) L->ve[i];
                if (f < 0.0003)
                    continue;
                f *= (double) k[40 + i];
                x = i * WA_P;
                o0 = (double) L->oi[i];
                L->op[i32 (x)] = (float) ((double) L->op[i32 (x)] + o0);
                if ((double) L->op[i32 (x)] >= 1)
                    L->op[i32 (x)] = (float) ((double) L->op[i32 (x)] - 1);
                L->op[i32 (x + 1)] = (float) ((double) L->op[i32 (x + 1)] + (o0 * 1.0016 + 0.35 / sr));
                if ((double) L->op[i32 (x + 1)] >= 1)
                    L->op[i32 (x + 1)] = (float) ((double) L->op[i32 (x + 1)] - 1);
                L->op[i32 (x + 2)] = (float) ((double) L->op[i32 (x + 2)] + o0 * 2.003);
                if ((double) L->op[i32 (x + 2)] >= 1)
                    L->op[i32 (x + 2)] = (float) ((double) L->op[i32 (x + 2)] - 1);
                L->op[i32 (x + 3)] = (float) ((double) L->op[i32 (x + 3)] + std::min<double> (0.45, o0 * 2.71));
                if ((double) L->op[i32 (x + 3)] >= 1)
                    L->op[i32 (x + 3)] = (float) ((double) L->op[i32 (x + 3)] - 1);
                L->op[i32 (x + 4)] = (float) ((double) L->op[i32 (x + 4)] + std::min<double> (0.45, o0 * 5.18));
                if ((double) L->op[i32 (x + 4)] >= 1)
                    L->op[i32 (x + 4)] = (float) ((double) L->op[i32 (x + 4)] - 1);
                u = std::sin (6.2831853 * (double) L->op[i32 (x)]);
                u2 = std::sin (6.2831853 * (double) L->op[i32 (x + 1)]);
                u3 = std::sin (6.2831853 * (double) L->op[i32 (x + 2)]) * 0.14 + (std::sin (6.2831853 * (double) L->op[i32 (x + 3)]) * 0.3 + std::sin (6.2831853 * (double) L->op[i32 (x + 4)]) * 0.12) * a;
                l += (u + u2 * 0.35 + u3) * f;
                r += (u2 + u * 0.35 + u3) * f;
            }
            svf (s, 0, n1 * (double) k[21] * b * b * 0.5, (double) k[0], (double) k[1], (double) k[2]);
            L->tL = l + this->bp;
            L->tR = r + this->bp * 0.8;
            return;
        case 22:
            if (ctl)
            {
                u = TAB_SEA[std::min<int> (4, i32 (a * 5))];
                x = this->playing || this->held > 0 ? this->bt / u : this->clock / sr / (u * 0.6);
                for (i = 0; i < 2; i++)
                {
                    f = x * (i != 0 ? 0.75 : 1) + i * 0.43;
                    f -= std::floor (f);
                    l = f < 0.38 ? std::pow (f / 0.38, 2.4) : std::pow (1 - (f - 0.38) / 0.62, 1.7);
                    l = 0.07 + l * (0.93 - 0.25 * i);
                    k[20 + i] = (float) l;
                    k[22 + i] = (float) (f < 0.38 ? 0 : std::pow (std::sin (3.14159265 * std::min<double> (1, (f - 0.36) / 0.64)), 1.5));
                    coef (k, i * 3, (160 + 1500 * l * l) * (0.8 + a) * std::sqrt (R), 1);
                }
                coef (k, 6, 75 * std::sqrt (R), 0.7);
                coef (k, 9, 4200 * std::sqrt (R), 1.1);
                s[30] = (float) ((double) s[30] + (rand () - (double) s[30]) * 0.01);
            }
            l = svf (s, 0, n1, (double) k[0], (double) k[1], (double) k[2]) * (double) k[20] + this->bp * 0.35 * (double) k[20];
            r = svf (s, 2, n2, (double) k[3], (double) k[4], (double) k[5]) * (double) k[21] + this->bp * 0.35 * (double) k[21];
            svf (s, 4, n1 + n2, (double) k[6], (double) k[7], (double) k[8]);
            u = this->bp * (0.5 + 2.2 * a) * ((double) k[20] + (double) k[21]);
            svf (s, 6, n1, (double) k[9], (double) k[10], (double) k[11]);
            x = this->bp * (double) k[22];
            svf (s, 8, n2, (double) k[9], (double) k[10], (double) k[11]);
            f = this->bp * (double) k[23];
            {
                const double t12 = (double) s[31] * 0.9994;
                s[31] = (float) (t12 + (uni () < 0.004 ? uni () : 0) * 0.5);
            }
            if ((double) s[31] > 1)
                s[31] = (float) 1;
            x *= b * (0.5 + (double) s[31]);
            f *= b * (0.5 + (double) s[31]);
            L->tL = l + r * 0.45 + u + x + f * 0.4;
            L->tR = r + l * 0.45 + u + f + x * 0.4;
            return;
        default:
            if (ctl)
                vowel (L, a, false, 0, 1);
            l = this->iL;
            r = this->iR;
            formant (L, l, r, 5);
            x = std::sqrt (b);
            L->tL = l * (1 - x) + L->tL * 8 * x;
            L->tR = r * (1 - x) + L->tR * 8 * x;
    }
}

double WAEngine::saw (double p, double d)
{
    double x = 0;
    x = 2 * p - 1;
    if (p < d)
    {
        p /= d;
        x -= p + p - p * p - 1;
    }
    else
    {
        if (p > 1 - d)
        {
            p = (p - 1) / d;
            x -= p * p + p + p + 1;
        }
    }
    return x;
}

bool WAEngine::onset (Layer* L, int v)
{
    bool o = false;
    double g = 0, n = 0;
    g = (double) L->sg[v];
    n = (double) L->sn[v];
    o = g > 0 && ((L->kk[v] > 0 || (double) L->osg[v] == 0) || std::abs (n - (double) L->osn[v]) > 0.3);
    L->kk[v] = 0;
    L->osg[v] = (float) g;
    if (g > 0)
        L->osn[v] = (float) n;
    return o;
}

void WAEngine::play (Layer* L, double w, double gr)
{
    double q = 0, t = 0;
    bool all = false;
    int v = 0, h = 0, b = 0;
    h = -1;
    b = -1;
    all = (L->keys || L->aon) || w == 1;
    q = 16 / this->sr;
    for (v = 0; v < WA_V; v++)
    {
        if ((double) L->sg[v] > 0)
        {
            if (h < 0 || (double) L->sn[v] > (double) L->sn[h])
                h = v;
            if (b < 0 || (double) L->sn[v] < (double) L->sn[b])
                b = v;
        }
    }
    for (v = 0; v < WA_V; v++)
    {
        if (onset (L, v))
        {
            L->gct[v] = (float) (gr > 0 && (double) L->age[v] > 0.11 && uni () < gr * 1.2 ? 0.045 : 0);
            L->gcr[v] = (float) std::pow ((double) 2, (pitchOf (degree ((double) L->sn[v]) + 1) - pitchOf (degree ((double) L->sn[v]))) / 12);
            L->age[v] = 0;
        }
        else
            L->age[v] = (float) ((double) L->age[v] + q);
        if ((double) L->gct[v] > 0)
            L->gct[v] = (float) ((double) L->gct[v] - q);
        L->fq[v] = (float) ((double) L->sfq[v] * ((double) L->gct[v] > 0 ? (double) L->gcr[v] : 1));
        t = all || v == h ? 1 : v == b ? w : 0;
        if ((double) L->sg[v] > 0 || (double) L->ve[v] < 0.0005)
            L->wv[v] = (float) ((double) L->wv[v] + (t - (double) L->wv[v]) * ((double) L->ve[v] < 0.01 ? 1 : 0.05));
    }
}

void WAEngine::ring (Layer* L)
{
    int i = 0, j = 0, e = 0;
    double l = 0, r = 0, u = 0, x = 0, y = 0, d = 0;
    float* X = nullptr;
    float* Y = nullptr;
    float* C = nullptr;
    float* S = nullptr;
    float* D = nullptr;
    float* T = nullptr;
    float* G = nullptr;
    X = L->bx;
    Y = L->by;
    C = L->bc;
    S = L->bs;
    D = L->bd;
    T = L->bl8;
    G = L->bg;
    l = 0;
    r = 0;
    for (i = 0; i < 8; i++)
    {
        if ((double) T[i] > 0)
        {
            u = 0;
            e = i * 8 + 8;
            for (j = e - 8; j < e; j++)
            {
                x = (double) X[j];
                y = (double) Y[j];
                d = (double) D[j];
                if (d == 0)
                    continue;
                X[j] = (float) ((x * (double) C[j] - y * (double) S[j]) * d);
                y = (x * (double) S[j] + y * (double) C[j]) * d;
                Y[j] = (float) y;
                u += y;
            }
            l += u * (double) G[i * 2];
            r += u * (double) G[i * 2 + 1];
        }
    }
    this->eL = l;
    this->eR = r;
}

void WAEngine::bell (Layer* L, double f, double v, double a, double b)
{
    double sr = 0, bd = 0, x = 0, r = 0, g = 0, t = 0, w = 0;
    int i = 0, j = 0, q = 0;
    const double* A = nullptr;
    const double* B = nullptr;
    sr = this->sr;
    A = WA_BELL[0];
    B = WA_BELL[1];
    q = 0;
    bd = 1e18;
    for (i = 0; i < 8; i++)
    {
        if ((double) L->bl8[i] < bd)
        {
            bd = (double) L->bl8[i];
            q = i;
        }
    }
    t = 9 * std::pow (220 / std::max<double> (60, f), 0.45);
    L->bl8[q] = (float) (t * 2 * sr);
    for (i = 0; i < 8; i++)
    {
        r = A[i * 3] + (B[i * 3] - A[i * 3]) * (a < 0.35 ? 0 : a > 0.65 ? 1 : (a - 0.35) / 0.3);
        g = A[i * 3 + 1] + (B[i * 3 + 1] - A[i * 3 + 1]) * a;
        x = A[i * 3 + 2] + (B[i * 3 + 2] - A[i * 3 + 2]) * a;
        j = q * 8 + i;
        w = f * r * (1 + rand () * 0.0012);
        if (w > sr * 0.42)
            g = 0;
        g *= v * 0.3 * std::pow (1 / (1 + std::pow (w / (700 + 7000 * b * b), (double) 2)), 0.5);
        w = 6.2831853 * std::min<double> (w, sr * 0.42) / sr;
        L->bx[j] = (float) g;
        L->by[j] = 0;
        L->bc[j] = (float) std::cos (w);
        L->bs[j] = (float) std::sin (w);
        L->bd[j] = (float) std::exp (-6.9 / (t * x * sr));
    }
    x = (rand () * 0.6 + 1) * 0.78539816;
    L->bg[q * 2] = (float) std::cos (x);
    L->bg[q * 2 + 1] = (float) std::sin (x);
    L->s[3] = (float) (v * (0.05 + 0.5 * b));
}

void WAEngine::ladder (Layer* L)
{
    double x = 0, bass = 0, a = 0, t = 0, top = 0;
    int n = 0, i = 0, j = 0, m = 0;
    float* P = nullptr;
    float* D = nullptr;
    n = 0;
    bass = 0;
    m = 0;
    P = this->pc;
    if (L->keys)
    {
        for (i = 0; i < WA_V; i++)
        {
            if ((double) L->sg[i] > 0)
            {
                if (! (n != 0) || (double) L->sn[i] < bass)
                    bass = (double) L->sn[i];
                n++;
            }
        }
        if (! (n != 0))
        {
            this->ln = 0;
            return;
        }
        if (n == 1)
        {
            chordOf (bass);
            for (i = 0; i < this->cn; i++)
                P[m++] = (float) std::fmod ((double) this->ch[i], 12);
        }
        else
        {
            for (i = 0; i < WA_V; i++)
            {
                if ((double) L->sg[i] > 0)
                    P[m++] = (float) std::fmod ((double) L->sn[i] - bass, 12);
            }
        }
        a = bass;
    }
    else
    {
        chordOf (L->lr);
        for (i = 0; i < this->cn; i++)
            P[m++] = (float) std::fmod ((double) this->ch[i], 12);
        a = L->lr;
        if (L->nn1)
            bass = (double) L->sn[0];
        else
        {
            bass = a;
            while (bass > 50)
                bass -= 12;
            while (bass < 38)
                bass += 12;
            bass = nearest (bass + L->pitch, a, this->ch, this->cn);
        }
        for (i = 0; i < m; i++)
        {
            x = std::fmod ((double) P[i] + a - bass, 12);
            P[i] = (float) (x < 0 ? x + 12 : x);
        }
    }
    for (i = 1; i < m; i++)
    {
        x = (double) P[i];
        for (j = i - 1; j >= 0 && (double) P[j] > x; j--)
            P[j + 1] = (float) (double) P[j];
        P[j + 1] = (float) x;
    }
    D = this->lad;
    n = 0;
    D[n++] = (float) bass;
    top = std::min<double> (std::max<double> (90, bass + 24), bass + 46);
    for (i = 0; i < m; i++)
    {
        if ((double) P[i] > 4.5 && (double) P[i] < 9.5)
        {
            D[n++] = (float) (bass + (double) P[i]);
            break;
        }
    }
    for (j = 1; j < 5; j++)
    {
        for (i = 0; i < m; i++)
        {
            t = bass + j * 12 + (double) P[i];
            if (t - (double) D[n - 1] > 0.5 && t <= top && n < 16)
                D[n++] = (float) t;
        }
    }
    this->ln = n;
}

int WAEngine::rung (int i)
{
    int T = 0;
    T = this->ln - 1;
    if (T < 1)
        return 0;
    i = i % (2 * T);
    return i > T ? 2 * T - i : i;
}

void WAEngine::phrase (int p, double ua, double ur, double z, double acc, double sw, double oc, Layer* L)
{
    double bar = 0, sr = 0, x = 0, v = 0, t0 = 0, d = 0, vy = 0, r = 0;
    int n = 0, j = 0, m = 0, i = 0, k = 0, h = 0;
    const Fig* F = nullptr;
    const FStep* st = nullptr;
    float* D = nullptr;
    const FEv* e = nullptr;
    F = figOf (L, p);
    n = F->steps;
    j = i32 (std::fmod (ur, n));
    bar = std::floor (ua / n);
    st = F->at (i32 (std::fmod (bar, F->bars)), j);
    D = this->lad;
    m = this->ln;
    sr = this->sr;
    t0 = 1 + ((j & 1) != 0 ? sw * 0.45 * z : 0);
    vy = L != nullptr ? L->vry : 0;
    this->ec = 0;
    if (m < 1)
        return;
    if (vy > 0 && bar != L->vb)
    {
        L->vb = bar;
        r = uni ();
        L->vsh = r < vy * (std::fmod (bar, 4) == 3 ? 1 : 0.55) ? TAB_VARY[i32 (uni () * 4)] : 0;
    }
    if (vy > 0 && st->n == 0 && (j & 1) != 0 && uni () < vy * 0.13)
    {
        {
            const int t3 = L->vl;
            k = t3 + (uni () < 0.5 ? 1 : -1);
        }
        if (k > 0 && k < m)
            put ((double) D[k], (0.6 - 0.3 * acc) * orElse (WA_FIGG[p], 1), t0, z, oc);
    }
    for (i = 0; i < st->n; i++)
    {
        e = st->e + i;
        v = (e->v[2] == 2 ? 0.6 + 0.55 * acc : e->v[2] == 0 ? 0.6 - 0.42 * acc : 0.6) * orElse (WA_FIGG[p], 1);
        d = e->v[4] * z;
        if (e->v[0] == 0)
        {
            h = e->v[1];
            r = e->v[3];
            if (vy > 0 && j > 0 && e->v[2] < 2)
            {
                x = uni ();
                k = h;
                if (j >= n >> 1)
                    k += L->vsh;
                if (x < vy * 0.3)
                    k += uni () < 0.5 ? 1 : -1;
                else
                {
                    if (x < vy * 0.42)
                        continue;
                }
                if (k > 0 && k < m)
                {
                    if (k != h)
                        r = 0;
                    h = k;
                }
                if (x > 1 - vy * 0.12 && h + 2 < m)
                    put ((double) D[h + 2], v * 0.6, t0 + z * 0.5, d * 0.5, oc);
            }
            k = rung (h);
            if (L != nullptr)
                L->vl = k;
            x = (double) D[k];
            if (r != 0)
                x = over (k);
            put (x, v, t0 + i * 0.006 * sr, d, oc);
        }
        else
        {
            if (e->v[0] == 1)
            {
                for (k = 0; k < std::min<int> (m, 9); k++)
                    put ((double) D[k], v * (0.7 + 0.35 * k / m), t0 + k * std::min<double> (0.042 * sr, z * e->v[4] * 0.08) * (1 - 0.03 * k), d, oc);
            }
            else
            {
                if (e->v[0] == 2)
                {
                    for (k = 0; k < std::min<int> (7, m); k++)
                        put ((double) D[m - 1 - k], v * 0.75, t0 + k * std::min<double> (0.05 * sr, z * e->v[4] * 0.09), d, oc);
                }
                else
                {
                    for (k = 0; k < m; k++)
                        put ((double) D[k], v * (0.5 + 0.6 * k / m), t0 + d * std::pow ((double) k / m, 0.85), d / m * 2, oc);
                }
            }
        }
    }
}

void WAEngine::put (double n, double v, double t, double d, double oc)
{
    int i = 0;
    n += 12 * oc;
    while (n > 100)
        n -= 12;
    i = this->ec;
    if (i >= 24)
        return;
    this->en[i] = (float) n;
    this->ev[i] = (float) v;
    this->et[i] = (float) t;
    this->ed[i] = (float) d;
    this->ec = i + 1;
}

double WAEngine::over (int k)
{
    int i = 0;
    double x = 0, y = 0, d = 0;
    x = (double) this->lad[k];
    y = pitchOf (degree (x) + 1);
    if (std::abs (y - x - 2) > 0.1)
        return x;
    for (i = 0; i < this->ln; i++)
    {
        d = std::fmod (std::abs ((double) this->lad[i] - y), 12);
        if ((std::abs (d - 1) < 0.2 || std::abs (d - 11) < 0.2) || std::abs (d - 6) < 0.2)
            return x;
    }
    return y;
}

void WAEngine::string (Layer* L, double n, double v, double w, double b, double hm)
{
    int i = 0, j = 0, m = 0;
    double sr = 0, f = 0, bd = 0, P = 0, e = 0, x = 0, y = 0, T = 0, q = 0, g = 0, fh = 0, be = 0, ed = 0, o = 0;
    std::vector<float>* B = nullptr;
    sr = this->sr;
    f = 440 * std::pow ((double) 2, (n - 69) / 12);
    j = 0;
    bd = 1e18;
    if (f > sr * 0.2)
        return;
    for (i = 0; i < WA_HV; i++)
    {
        if ((double) L->ht[i] > 0 && std::abs ((double) L->hn0[i] - n) < (hm != 0 ? 0.01 : 0.3) && L->hwt[i] == 0)
            mute (L, i, 0.12);
        x = (double) L->ht[i];
        if (x < bd)
        {
            bd = x;
            j = i;
        }
    }
    B = &L->hs[j];
    m = (int) B->size();
    P = sr / f;
    if (P > m - 8)
        return;
    T = 5.2 * std::pow (196 / f, 0.55) * (1 + 0.35 * b);
    if (T > 9)
        T = 9;
    g = std::pow ((double) 10, -3 / (f * T));
    fh = std::min<double> (sr * 0.4, std::max<double> (3000, f * 3));
    q = std::pow ((double) 10, -3 / (f * (0.42 + 0.9 * b))) / g;
    q = (1 - q * q) / (2 * (1 - std::cos (6.2831853 * fh / sr)));
    q = q <= 0 ? 0 : q >= 0.25 ? 0.5 : (1 - std::sqrt (1 - 4 * q)) * 0.5;
    be = orElse (hm, 0.4 - 0.25 * b);
    ed = std::max<double> (3, sr * 0.0009 * std::pow (0.07, b)) / P;
    o = 1 / std::sqrt (be * (1 - be));
    if (ed > be)
        ed = be;
    fill (*B, 0);
    for (i = 1; i < P + 4; i++)
    {
        y = (P - i) / P;
        y -= std::floor (y);
        if (y > 0.5 + be * 0.5)
            y -= 1;
        e = (be * 0.5 - std::abs (y - be * 0.5)) / ed + 0.5;
        e = e <= 0 ? 0 : e >= 1 ? 1 : e * e * (3 - 2 * e);
        (*B)[(size_t) (m - i)] = (float) ((e - be) * o + rand () * 0.05 * (0.4 + b));
    }
    L->hw[j] = 0;
    L->hn0[j] = (float) n;
    L->hf[j] = (float) f;
    L->hg[j] = (float) g;
    L->hz1[j] = (float) q;
    L->hx[j] = 0;
    L->ha[j] = (float) (v * 0.3);
    L->he[j] = 0;
    L->ht[j] = (float) (T * 1.1 * sr);
    L->hwt[j] = i32 (w);
    L->hdm[j] = 0;
    x = (n - 62) / 34;
    x = x < -0.85 ? -0.85 : x > 0.85 ? 0.85 : x;
    L->hpl[j] = (float) std::cos ((x + 1) * 0.78539816);
    L->hpr[j] = (float) std::sin ((x + 1) * 0.78539816);
    tuneS (L, j);
}

void WAEngine::mute (Layer* L, int i, double t)
{
    double g = 0;
    g = std::pow ((double) 10, -3 / ((double) L->hf[i] * t));
    if (g < (double) L->hg[i])
        L->hg[i] = (float) g;
    L->ht[i] = (float) std::min<double> ((double) L->ht[i], t * 1.2 * this->sr);
    L->hdm[i] = 1;
}

void WAEngine::tuneS (Layer* L, int i)
{
    int k = 0;
    double d = 0, x = 0;
    d = this->sr / ((double) L->hf[i] * L->bend) - (double) L->hz1[i];
    k = i32 (d);
    if (k > (int) L->hs[i].size() - 6)
        k = (int) L->hs[i].size() - 6;
    if (k < 3)
        k = 3;
    x = d - k;
    L->hi[i] = k;
    L->hq0[i] = (float) (-x * (x - 1) * (x - 2) / 6);
    L->hq1[i] = (float) ((x + 1) * (x - 1) * (x - 2) / 2);
    L->hq2[i] = (float) (-(x + 1) * x * (x - 2) / 2);
    L->hq3[i] = (float) ((x + 1) * x * (x - 1) / 6);
}

void WAEngine::arpV (Layer* L)
{
    int i = 0, j = 0;
    double sr = 0, x = 0, z = 0, u = 0, ua = 0;
    sr = this->sr;
    x = WA_FLOW[L->ar];
    z = sr * 60 / this->bpm / x;
    for (i = 0; i < 24; i++)
    {
        if ((double) L->aqt[i] > 0)
        {
            L->aqt[i] = (float) ((double) L->aqt[i] - 16);
            if ((double) L->aqt[i] <= 0)
            {
                j = L->aj = (L->aj + 1) % WA_V;
                L->asn[j] = (float) (L->sc[j] = (float) (double) L->aqn[i]);
                L->asg[j] = (float) (double) L->aqv[i];
                L->avd[j] = (float) (double) L->aqv[i];
                L->kk[j] = 1;
                L->avt[j] = (float) std::max<double> ((double) L->aqd[i] * 0.94, 0.06 * sr);
                if ((double) L->ve[j] > 0.02)
                    L->ve[j] = (float) ((double) L->ve[j] * 0.5);
            }
        }
    }
    for (j = 0; j < WA_V; j++)
    {
        if ((double) L->avt[j] > 0)
        {
            L->avt[j] = (float) ((double) L->avt[j] - 16);
            L->asg[j] = (float) ((double) L->asg[j] + ((double) L->avd[j] * L->sus - (double) L->asg[j]) * L->dcc);
            if ((double) L->avt[j] <= 0)
            {
                L->avt[j] = 0;
                L->asg[j] = 0;
            }
        }
    }
    if (L->lr != L->hr0 && ! L->keys)
    {
        L->hr0 = L->lr;
        L->hn = 0;
        chordOf (L->lr);
        for (j = 0; j < WA_V; j++)
        {
            if (std::abs (nearest ((double) L->asn[j], L->lr, this->ch, this->cn) - (double) L->asn[j]) > 0.3)
            {
                L->asg[j] = 0;
                L->avt[j] = (float) -1;
            }
        }
    }
    for (j = 0; j < WA_V; j++)
    {
        if ((double) L->avt[j] < 0 && (double) L->asg[j] == 0)
            L->ve[j] = (float) ((double) L->ve[j] * 0.985);
    }
    u = std::floor ((this->bt - 0.003 * this->bpm / 60) * x + 0.0001);
    if (((u < 0 || u == L->step) || ! (this->playing || this->held > 0)) || (! L->keys && L->gate < 0.0005))
        return;
    L->step = ua = u;
    if (L->hn == 0)
    {
        L->ho = u;
        L->hn = 1;
    }
    u -= L->ho;
    if (u < 0)
    {
        L->ho = L->step;
        u = 0;
    }
    ladder (L);
    phrase (L->arp, ua, u, z, L->aac0, L->asw, L->aoc, L);
    for (i = 0; i < this->ec; i++)
        arpQ (L, (double) this->en[i], (double) this->ev[i] * (this->ec > 3 ? 0.6 : 1), (double) this->et[i], (double) this->ed[i]);
}

void WAEngine::arpQ (Layer* L, double n, double v, double t, double d)
{
    int i = 0;
    for (i = 0; i < 24; i++)
    {
        if ((double) L->aqt[i] <= 0)
        {
            L->aqn[i] = (float) n;
            L->aqv[i] = (float) v;
            L->aqt[i] = (float) t;
            L->aqd[i] = (float) d;
            return;
        }
    }
}

void WAEngine::dly (Layer* L)
{
    int i = 0, m = 0;
    double sr = 0, l = 0, r = 0, a = 0, b = 0, d = 0, n = 0, x = 0;
    std::vector<float>* B = nullptr;
    std::vector<float>* C = nullptr;
    if (L->dym <= 0 && L->yw == 0)
        return;
    sr = this->sr;
    l = this->oL;
    r = this->oR;
    B = &L->yl;
    C = &L->yr;
    if ((L->yc++ & 15) == 0)
    {
        d = std::min<double> ((int) B->size() - 4, L->dyt * 60 / this->bpm * sr);
        if (L->yd == 0)
            L->yd = d;
        L->yt = d;
        L->yk = 1 - std::exp (-6.2831853 * 500 * std::pow ((double) 26, L->dyo) / sr);
        L->yx += (L->dym - L->yx) * 0.03;
        L->yf += (L->dyf - L->yf) * 0.03;
        L->ys += (L->dys - L->ys) * 0.03;
        if (L->dym <= 0 && L->yx < 0.0004)
        {
            L->yx = 0;
            L->yw = 0;
            L->yd = 0;
            fill (*B, 0);
            fill (*C, 0);
            fill (L->yz, 0);
            return;
        }
    }
    m = (int) B->size() - 1;
    L->yw = 1;
    L->yd += (L->yt - L->yd) * 0.0003;
    d = L->yd;
    i = i32 (d);
    n = d - i;
    a = (double) (*B)[(size_t) ((L->yp - i) & m)];
    a += ((double) (*B)[(size_t) ((L->yp - i - 1) & m)] - a) * n;
    b = (double) (*C)[(size_t) ((L->yp - i) & m)];
    b += ((double) (*C)[(size_t) ((L->yp - i - 1) & m)] - b) * n;
    L->yz[0] = (float) ((double) L->yz[0] + (a - (double) L->yz[0]) * L->yk);
    L->yz[1] = (float) ((double) L->yz[1] + (b - (double) L->yz[1]) * L->yk);
    a = (double) L->yz[0];
    b = (double) L->yz[1];
    L->yz[2] = (float) ((double) L->yz[2] + (a - (double) L->yz[2]) * 0.012);
    L->yz[3] = (float) ((double) L->yz[3] + (b - (double) L->yz[3]) * 0.012);
    a -= (double) L->yz[2];
    b -= (double) L->yz[3];
    x = (l + r) * 0.6;
    (*B)[(size_t) (L->yp)] = (float) (l + (x - l) * L->ys + (a + (b - a) * L->ys) * L->yf);
    (*C)[(size_t) (L->yp)] = (float) (r * (1 - L->ys) + (b + (a - b) * L->ys) * L->yf);
    L->yp = (L->yp + 1) & m;
    this->oL = l + a * L->yx * 1.25;
    this->oR = r + b * L->yx * 1.25;
}

void WAEngine::rvb (Layer* L)
{
    double a = 0, b = 0, k = 0, m = 0, l = 0, r = 0;
    int w = 0, c = 0, i = 0;
    float* X = nullptr;
    float* Y = nullptr;
    float* U = nullptr;
    float* V = nullptr;
    const double* H = nullptr;
    if (L->rym <= 0 && ! L->ru)
        return;
    X = L->rx;
    Y = L->ry;
    U = L->ru1;
    V = L->ru2;
    H = WA_HB;
    w = L->rw;
    c = L->rc;
    l = this->oL;
    r = this->oR;
    if (! L->ru)
    {
        L->ru = true;
        L->rk = 0;
        L->rn = 0;
        fill (L->rx, 0);
        fill (L->ry, 0);
        fill (L->ru1, 0);
        fill (L->ru2, 0);
        fill (L->ro, 0);
        fill (L->rq, 0);
    }
    X[w] = (float) l;
    Y[w] = (float) r;
    L->rw = (w + 1) & 63;
    if ((L->rn ^= 1) == 1)
    {
        k = w - 11;
        a = (double) X[i32 (k) & 63] * 0.5;
        b = (double) Y[i32 (k) & 63] * 0.5;
        for (i = 0; i < 6; i++)
        {
            m = 2 * i + 1;
            a += H[i] * ((double) X[i32 (k - m) & 63] + (double) X[i32 (k + m) & 63]);
            b += H[i] * ((double) Y[i32 (k - m) & 63] + (double) Y[i32 (k + m) & 63]);
        }
        i = L->rk;
        L->ri[i] = (float) a;
        L->rj[i] = (float) b;
        c = L->rc = (c + 1) & 31;
        U[c] = (float) (double) L->ro[i];
        V[c] = (float) (double) L->rq[i];
        if (++L->rk > 63)
        {
            L->rk = 0;
            rvRun (L);
        }
        a = (double) U[(c - 6) & 31];
        b = (double) V[(c - 6) & 31];
    }
    else
    {
        a = b = 0;
        for (i = 0; i < 6; i++)
        {
            a += H[i] * ((double) U[(c - 6 - i) & 31] + (double) U[(c - 5 + i) & 31]);
            b += H[i] * ((double) V[(c - 6 - i) & 31] + (double) V[(c - 5 + i) & 31]);
        }
        a *= 2;
        b *= 2;
    }
    L->rmx += (L->rym - L->rmx) * 0.0006;
    m = L->rmx;
    k = 1 - m * 0.45;
    this->oL = l * k + a * m * 1.9;
    this->oR = r * k + b * m * 1.9;
}

void WAEngine::harp (Layer* L, bool ctl)
{
    int i = 0, j = 0, l = 0, r = 0, q = 0;
    double sr = 0, u = 0, x = 0, y = 0, F = 0, v = 0;
    float* s = nullptr;
    float* k = nullptr;
    sr = this->sr;
    s = L->s;
    k = L->k;
    l = 0;
    r = 0;
    if (ctl)
    {
        i = std::min<int> (7, i32 (L->q1 * 8));
        x = WA_FLOW[i];
        L->nn1 = ! L->keys && nn (L) == 1 && L->pamt > 0 && this->g.lead != L->i + 1;
        u = std::floor ((this->bt - 0.003 * this->bpm / 60) * x + 0.0001);
        q = nn (L);
        if (L->lr != L->hr0 && ! L->keys)
        {
            chordOf (L->lr);
            for (j = 0; j < WA_HV; j++)
            {
                if ((double) L->ht[j] > 0 && L->hr0 > 0)
                {
                    y = nearest ((double) L->hn0[j], L->lr, this->ch, this->cn);
                    if (std::abs (y - (double) L->hn0[j]) > 0.3)
                        mute (L, j, 0.5);
                }
            }
            L->hr0 = L->lr;
            L->hn = 0;
        }
        if (L->keys && q == 0)
        {
            for (j = 0; j < WA_HV; j++)
            {
                if ((double) L->ht[j] > 0 && ! (L->hdm[j] != 0))
                    mute (L, j, 0.15 + L->rel * 1.6);
            }
        }
        if (u >= 0 && u != L->step && q > 0 && (L->keys || (L->gate > 0.0005 && (this->playing || this->held > 0))))
        {
            L->step = F = u;
            if (L->hn == 0)
            {
                L->ho = u;
                L->hn = 1;
            }
            u = u - L->ho;
            if (u < 0)
            {
                L->ho = L->step;
                u = 0;
            }
            ladder (L);
            v = 1;
            if (L->keys)
            {
                v = 0;
                for (i = 0; i < WA_V; i++)
                {
                    if ((double) L->sg[i] > 0)
                    {
                        y = L->atk < 0.03 ? (double) L->sg[i] : std::min<double> ((double) L->sg[i], (double) L->ve[i]);
                        if (y > v)
                            v = y;
                    }
                }
                v *= 1.43;
            }
            phrase (L->arp, F, u, sr * 60 / this->bpm / x, L->aac0, L->asw, L->aoc, L);
            for (i = 0; i < this->ec; i++)
            {
                {
                    const double t1 = (double) this->en[i];
                    const double t2 = v * (double) this->ev[i];
                    const double t3 = t2 * (1.02 + 0.05 * rand ()) * (this->ec > 3 ? 0.8 : 1);
                    const double t4 = (double) this->et[i];
                    string (L, t1, t3, t4 + uni () * 0.004 * sr, L->q2);
                }
            }
        }
    }
    strings (L, ctl);
}

void WAEngine::strings (Layer* L, bool ctl)
{
    int i = 0, q = 0, m = 0, w = 0, j = 0, n = 0;
    double sr = 0, x = 0, y = 0, l = 0, r = 0, c = 0;
    float* s = nullptr;
    float* k = nullptr;
    std::vector<float>* B = nullptr;
    float* ht = nullptr;
    float* hx = nullptr;
    float* he = nullptr;
    int* hw = nullptr;
    int* al = nullptr;
    int* wt = nullptr;
    std::vector<float>* S = nullptr;
    int* hi = nullptr;
    float* q0 = nullptr;
    float* q1 = nullptr;
    float* q2 = nullptr;
    float* q3 = nullptr;
    float* z1 = nullptr;
    float* hg = nullptr;
    float* ha = nullptr;
    float* pl = nullptr;
    float* pr = nullptr;
    s = L->s;
    k = L->k;
    sr = this->sr;
    l = 0;
    r = 0;
    if (ctl)
    {
        if (L->lfp > 0 || L->hbd)
        {
            L->hbd = L->lfp > 0;
            for (j = 0; j < WA_HV; j++)
            {
                if ((double) L->ht[j] > 0)
                    tuneS (L, j);
            }
        }
        if ((double) k[20] == 0)
        {
            coef (k, 0, 175, 0.9);
            coef (k, 3, 390, 0.8);
            coef (k, 6, 1150, 1.1);
            k[20] = (float) (1 - std::exp (-1 / (0.0012 * sr)));
        }
    }
    ht = L->ht;
    hx = L->hx;
    he = L->he;
    hw = L->hw;
    c = (double) k[20];
    n = L->hct;
    al = L->hal;
    wt = L->hwt;
    S = L->hs;
    hi = L->hi;
    q0 = L->hq0;
    q1 = L->hq1;
    q2 = L->hq2;
    q3 = L->hq3;
    z1 = L->hz1;
    hg = L->hg;
    ha = L->ha;
    pl = L->hpl;
    pr = L->hpr;
    if (ctl)
    {
        n = 0;
        for (j = 0; j < WA_HV; j++)
        {
            if ((double) ht[j] > 0)
                L->hal[n++] = j;
        }
        L->hct = n;
    }
    for (q = 0; q < n; q++)
    {
        j = al[q];
        if (wt[j] > 0)
        {
            wt[j]--;
            continue;
        }
        if ((double) ht[j] <= 0)
            continue;
        B = &S[j];
        m = (int) B->size() - 1;
        w = hw[j];
        i = w - hi[j];
        x = (double) (*B)[(size_t) ((i + 1) & m)] * (double) q0[j] + (double) (*B)[(size_t) (i & m)] * (double) q1[j] + (double) (*B)[(size_t) ((i - 1) & m)] * (double) q2[j] + (double) (*B)[(size_t) ((i - 2) & m)] * (double) q3[j];
        y = (x + ((double) hx[j] - x) * (double) z1[j]) * (double) hg[j];
        hx[j] = (float) x;
        (*B)[(size_t) (w)] = (float) y;
        hw[j] = (w + 1) & m;
        ht[j]--;
        he[j] = (float) ((double) he[j] + (1 - (double) he[j]) * c);
        y *= (double) ha[j] * (double) he[j];
        if ((double) ht[j] < 2000)
            y *= (double) ht[j] / 2000;
        l += y * (double) pl[j];
        r += y * (double) pr[j];
    }
    x = l;
    y = r;
    svf (s, 0, l, (double) k[0], (double) k[1], (double) k[2]);
    x += this->bp * 0.5;
    svf (s, 2, l, (double) k[3], (double) k[4], (double) k[5]);
    x += this->bp * 0.35;
    svf (s, 4, l, (double) k[6], (double) k[7], (double) k[8]);
    x += this->bp * 0.2;
    svf (s, 6, r, (double) k[0], (double) k[1], (double) k[2]);
    y += this->bp * 0.5;
    svf (s, 8, r, (double) k[3], (double) k[4], (double) k[5]);
    y += this->bp * 0.35;
    svf (s, 10, r, (double) k[6], (double) k[7], (double) k[8]);
    y += this->bp * 0.2;
    L->tL = x;
    L->tR = y;
}

double WAEngine::env01 (Layer* L)
{
    int v = 0;
    double m = 0;
    m = 0;
    for (v = 0; v < WA_V; v++)
    {
        if ((double) L->ve[v] > m)
            m = (double) L->ve[v];
    }
    return m * 1.7 > 1 ? 1 : m * 1.7;
}

void WAEngine::pluck (Layer* L, double f, double amp, double dec, double p)
{
    int i = 0;
    if (f > this->sr * 0.4)
        return;
    i = L->gi;
    spawn (L, f, amp, dec, 0, 0);
    L->gl[i] = (float) std::cos (p * 1.5707963);
    L->gr[i] = (float) std::sin (p * 1.5707963);
}

void WAEngine::comb (Layer* L, int v, double l, double r)
{
    double x = 0, f = 0, g = 0, yl = 0, yr = 0;
    int m = 0, i = 0, j = 0;
    std::vector<float>* bl = nullptr;
    std::vector<float>* br = nullptr;
    L->d[v] = (float) ((double) L->d[v] + ((double) L->dt[v] - (double) L->d[v]) * 0.006);
    bl = &L->cl[v];
    br = &L->cr[v];
    m = this->mask;
    x = L->w - (double) L->d[v];
    if (x < 0)
        x += this->size;
    i = i32 (x);
    f = x - i;
    j = (i + 1) & m;
    i &= m;
    L->zl[v] = (float) ((double) L->zl[v] + ((double) (*bl)[(size_t) (i)] + ((double) (*bl)[(size_t) (j)] - (double) (*bl)[(size_t) (i)]) * f - (double) L->zl[v]) * 0.7);
    L->zr[v] = (float) ((double) L->zr[v] + ((double) (*br)[(size_t) (i)] + ((double) (*br)[(size_t) (j)] - (double) (*br)[(size_t) (i)]) * f - (double) L->zr[v]) * 0.7);
    L->hl[v] = (float) ((double) L->hl[v] + (l - (double) L->hl[v]) * (double) L->hc[v]);
    L->hr[v] = (float) ((double) L->hr[v] + (r - (double) L->hr[v]) * (double) L->hc[v]);
    g = (double) L->g[v];
    yl = l - (double) L->hl[v] + g * (double) L->zl[v];
    yr = r - (double) L->hr[v] + g * (double) L->zr[v];
    (*bl)[(size_t) (L->w)] = (float) yl;
    (*br)[(size_t) (L->w)] = (float) yr;
    g = std::sqrt (1 - g * g) * 1.35 + 0.05;
    this->oL = yl * g;
    this->oR = yr * g;
}

double WAEngine::curve (const float* T, double p)
{
    int i = 0;
    double fi = 0;
    fi = p * 512;
    i = i32 (fi);
    if (i >= 512)
        return (double) T[512];
    return (double) T[i] + ((double) T[i + 1] - (double) T[i]) * (fi - i);
}

void WAEngine::layer (Layer* L, double beats, double bpf, bool run)
{
    int v = 0, i = 0, r0 = 0, cn = 0, w = 0, z = 0;
    bool live = false, one = false, ctl = false, lead = false, tune = false, tonal = false;
    double sr = 0, ph = 0, tb = 0, cyc = 0, p = 0, val = 0, mo = 0, ri = 0, rf = 0, ksum = 0, vt = 0, own = 0, st = 0, base = 0, top = 0, a = 0, bend = 0, t60 = 0, D = 0, raw = 0, T = 0, l = 0, r = 0, wl = 0, wr = 0, tl = 0, tr = 0, c0 = 0, c1 = 0, am = 0, fo = 0, mid = 0, sd = 0, an = 0;
    Voice* V = nullptr;
    float* C = nullptr;
    sr = this->sr;
    tb = (this->clock - L->trigClock) * bpf;
    live = run;
    one = L->mode == 3;
    if (L->mode == 0)
        ph = beats / L->rate;
    else
    {
        if (L->mode == 1)
        {
            if (run)
            {
                L->fph += L->hz / sr;
                if (L->fph > 1e6)
                    L->fph -= 1e6;
            }
            ph = L->fph;
        }
        else
        {
            ph = L->fired ? tb / L->rate : 0;
            if (one)
            {
                live = L->fired && ph < 1;
                if (ph > 0.99999)
                    ph = 0.99999;
            }
            else
                live = L->fired && (run || ph < 1);
        }
    }
    if (ph < 0)
        ph = 0;
    cyc = std::floor (ph);
    p = ph - cyc;
    if (cyc != L->cyc)
    {
        L->cyc = cyc;
        L->rnd[0] = 0;
        L->rnd[8] = 0;
        for (i = 1; i < 8; i++)
            L->rnd[i] = (float) rand ();
    }
    L->ph = p;
    val = curve (L->A, p);
    L->tv = curve (L->T, p);
    L->pv = curve (L->P, p);
    L->gv = curve (L->G, p);
    mo = this->g.morph;
    if (mo > 0)
    {
        val += (curve (L->A2, p) - val) * mo;
        L->tv += (curve (L->T2, p) - L->tv) * mo;
        L->pv += (curve (L->P2, p) - L->pv) * mo;
        L->gv += (curve (L->G2, p) - L->gv) * mo;
    }
    if (L->chaos > 0)
    {
        ri = p * 8;
        r0 = i32 (ri);
        rf = ri - r0;
        rf = rf * rf * (3 - 2 * rf);
        rf = L->chaos * ((double) L->rnd[r0] + ((double) L->rnd[r0 + 1] - (double) L->rnd[r0]) * rf);
        val += rf * 0.9;
        val = val < 0 ? 0 : val > 1 ? 1 : val;
        L->tv += rf * 0.5;
        L->tv = L->tv < 0 ? 0 : L->tv > 1 ? 1 : L->tv;
    }
    L->val = val + L->smc * (L->val - val);
    ksum = 0;
    V = this->V;
    ctl = (L->cnt++ & 15) == 0;
    if (ctl)
    {
        L->dcc = 1 - std::exp (-16 / (std::max<double> (0.01, L->dec) * 0.4 * sr));
        L->lfph += L->lfr * 16 / sr;
        if (L->lfph >= 1)
        {
            L->lfph -= std::floor (L->lfph);
            if (L->lfs == 4)
                L->lfn = rand ();
        }
        vt = L->lfph;
        L->lfv = L->lfs == 0 ? std::sin (6.2831853 * vt) : L->lfs == 1 ? 1 - 4 * std::abs (std::fmod (vt + 0.75, 1) - 0.5) : L->lfs == 2 ? 1 - 2 * vt : L->lfs == 3 ? (vt < 0.5 ? 1 : -1) : orElse (L->lfn, 0);
        own = (L->pv - 0.5) * 2 * L->pamt;
        st = L->pitch + own;
        lead = this->g.lead == L->i + 1;
        tune = L->pamt > 0 && ! lead && ! L->keys;
        top = this->g.root;
        if (lead)
        {
            base = this->g.root + (L->pamt > 0 ? own : 0);
            L->root = L->pq ? snap (jsround (base * 1000) / 1000) : base;
        }
        a = this->g.lead > 0 ? this->L[this->g.lead - 1].root : snap (this->g.root);
        if (! (a > 0))
            a = snap (this->g.root);
        if (a != L->lr)
        {
            if (L->lr > 0)
                L->damp = 1;
            L->lr = a;
        }
        chordOf (a);
        C = this->ch;
        cn = this->cn;
        L->shf = L->pitch;
        L->solo = -1;
        if (L->keys)
        {
            for (v = 0; v < WA_V; v++)
            {
                vt = V[v].vel * 0.7;
                if (V[v].gate != 0)
                {
                    if ((double) L->sg[v] == 0 || (double) L->vn[v] != V[v].note)
                    {
                        L->vd[v] = (float) 1;
                        L->vs[v] = 0;
                        L->vn[v] = (float) V[v].note;
                    }
                    if ((double) L->vs[v] == 0 && (double) L->ve[v] >= vt * 0.9)
                        L->vs[v] = (float) 1;
                    if ((double) L->vs[v] > 0)
                        L->vd[v] = (float) ((double) L->vd[v] + (L->sus - (double) L->vd[v]) * L->dcc);
                    L->sg[v] = (float) std::max<double> (0.00001, vt * (double) L->vd[v]);
                }
                else
                    L->sg[v] = 0;
                if (V[v].note >= 0)
                {
                    vt = V[v].note + st;
                    if (L->pq && L->pamt > 0)
                        vt = snap (vt);
                    L->sn[v] = (float) vt;
                }
            }
            base = this->g.root + st;
        }
        else
        {
            if (tune)
            {
                base = this->g.root + st;
                if (L->pq)
                    base = snap (jsround (base * 1000) / 1000);
                for (v = 0; v < WA_V; v++)
                {
                    L->sg[v] = (float) (v != 0 ? 0 : 0.8);
                    L->sn[v] = (float) base;
                }
            }
            else
            {
                for (v = 0; v < WA_V; v++)
                {
                    if (v >= cn)
                    {
                        L->sg[v] = 0;
                        continue;
                    }
                    vt = a + (double) C[v];
                    if (v > 0)
                    {
                        while (vt > top + 15)
                            vt -= 12;
                        while (vt < top + 2)
                            vt += 12;
                    }
                    this->cv[v] = (float) vt;
                }
                for (w = 0; w < 3; w++)
                {
                    for (v = 0; v < cn; v++)
                    {
                        for (z = 0; z < cn; z++)
                        {
                            vt = (double) this->cv[v] - (double) this->cv[z];
                            if (vt > 0.5 && vt < 1.5)
                                this->cv[z] = (float) ((double) this->cv[z] + 12);
                            else
                            {
                                if (vt > 12.5 && vt < 13.5)
                                    this->cv[z] = (float) ((double) this->cv[z] + 24);
                            }
                        }
                    }
                }
                for (v = 0; v < cn; v++)
                {
                    L->sn[v] = (float) nearest ((double) this->cv[v] + L->pitch, a, C, cn);
                    L->sg[v] = (float) (1 / std::sqrt ((double) cn));
                }
                L->shf = (double) L->sn[0] - (double) this->cv[0];
                if (L->tex == 3)
                {
                    base = -99;
                    for (v = 0; v < cn; v++)
                    {
                        if ((double) this->cv[v] > base)
                            base = (double) this->cv[v];
                    }
                    L->solo = base;
                }
                base = nearest (a + L->pitch, a, C, cn);
            }
        }
        if (L->av > 0 && waArps (L->tex))
        {
            L->nn1 = tune;
            arpV (L);
            L->aon = true;
            for (v = 0; v < WA_V; v++)
            {
                L->sg[v] = (float) (double) L->asg[v];
                L->sn[v] = (float) (double) L->asn[v];
            }
        }
        else
        {
            if (L->aon)
            {
                L->aon = false;
                fill (L->asg, 0);
                fill (L->aqt, 0);
                L->hr0 = -1;
            }
        }
        if (std::abs ((double) L->sn[0] - L->nk) > 0.3 || L->gate < 0.002)
        {
            L->nk = (double) L->sn[0];
            L->gst = 0;
            if (L->gate < 0.002)
                L->ge = 1;
        }
        if ((L->keys || L->aon) || L->sus > 0.999)
        {
            L->ge = 1;
        }
        else
        {
            if (L->gst == 0)
            {
                L->ge += (1 - L->ge) * (1 - std::exp (-16 / (std::max<double> (0.004, L->atk * 0.45) * sr)));
                if (L->ge > 0.93 && L->gate > 0.9)
                    L->gst = 1;
            }
            else
                L->ge += (L->sus - L->ge) * L->dcc;
        }
        bend = L->lfv * L->lfp * L->lfp * 12;
        L->bend = std::pow ((double) 2, bend / 12);
        for (v = 0; v < WA_V; v++)
        {
            if ((double) L->ve[v] < 0.001)
                L->sc[v] = (float) (double) L->sn[v];
            else
                L->sc[v] = (float) ((double) L->sc[v] + ((double) L->sn[v] - (double) L->sc[v]) * this->gld);
            L->sfq[v] = (float) (440 * std::pow ((double) 2, ((double) L->sc[v] - 69 + bend) / 12));
        }
        L->f = 440 * std::pow ((double) 2, (base - 69 + bend) / 12);
        if (L->f > sr * 0.2)
            L->f = sr * 0.2;
        L->ratio = L->f / 220;
        vt = (L->gv - 0.5) * 2;
        val = L->p1 + vt * L->g1;
        L->q1 = val < 0 ? 0 : val > 1 ? 1 : val;
        val = L->p2 + vt * L->g2;
        L->q2 = val < 0 ? 0 : val > 1 ? 1 : val;
        L->cal = calOf (L->tex, L->q1, L->q2);
        if (L->tuned > 0)
        {
            t60 = 0.04 * std::pow ((double) 120, L->ring);
            for (v = 0; v < WA_V; v++)
            {
                D = sr / std::min<double> (orElse ((double) L->sfq[v], 110), sr * 0.12);
                D = std::min<double> (D, this->size - 4);
                L->dt[v] = (float) (D - 0.4286);
                L->hc[v] = (float) (3.1 / D);
                L->g[v] = (float) std::min<double> (0.9985, std::pow (0.001, D / (sr * t60)));
            }
        }
        coef (L->fk, 0, 60 * std::pow ((double) 300, L->cut) * std::pow ((double) 2, (L->tv - 0.5) * 10 * L->tamt - this->g.breathe * 2.2 * (1 - this->brv) + L->lfv * L->lff * 3), 0.8 * std::pow (0.05, L->res));
        L->rg = 1 / (1 + 0.6 * L->res);
        L->aac = 1 - std::exp (-1 / ((L->tex > 1 ? 0.005 : 0.018) * sr));
        L->arc = 1 - std::exp (-1 / (std::min<double> (1.2, 0.03 + L->rel * 0.12) * sr));
        L->relc = 1 - std::exp (-1 / (std::max<double> (0.005, L->rel) * 0.4 * sr));
        L->atc = 1 - std::exp (-1 / (std::max<double> (0.004, L->atk * 0.45) * sr));
    }
    for (v = 0; v < WA_V; v++)
    {
        vt = (double) L->sg[v];
        L->ve[v] = (float) ((double) L->ve[v] + (vt - (double) L->ve[v]) * (L->aon ? (vt > (double) L->ve[v] ? L->aac : L->arc) : vt > (double) L->ve[v] ? (L->keys ? L->atc : 0.002) : L->keys ? (vt > 0 ? 0.01 : L->relc) : 0.002));
        if ((double) L->ve[v] < 0.0001 && vt == 0)
            L->ve[v] = 0;
        if ((double) L->ve[v] > ksum)
            ksum = (double) L->ve[v];
    }
    if (L->keys && L->mode < 2)
        live = true;
    L->gate += ((live ? 1 : 0) - L->gate) * (L->keys ? this->att : live ? L->atc : L->relc);
    if ((! L->on || (L->gate < 0.0002 && ! live)) || (L->keys && ksum == 0 && ! (L->held != 0)))
    {
        this->oL = 0;
        this->oR = 0;
        return;
    }
    if (L->keys)
    {
        if (ksum > 0)
            L->held = i32 (sr * 6);
        else
            L->held--;
    }
    if (L->nt >= 0)
    {
        L->fd -= 1 / (0.03 * sr);
        if (L->fd <= 0)
        {
            L->fd = 0;
            L->tex = i32 (L->nt);
            L->nt = -1;
            clearLayer (L);
            L->cal = calOf (L->tex, L->q1, L->q2);
        }
    }
    else
    {
        if (L->fd < 1)
        {
            L->fd += 1 / (0.08 * sr);
            if (L->fd > 1)
                L->fd = 1;
        }
    }
    tex (L, ctl);
    tonal = waTonal (L->tex);
    raw = L->keys && ! tonal && L->tex != 12 ? ksum * 1.4 : 1;
    T = L->tuned;
    l = L->tL * L->cal;
    r = L->tR * L->cal;
    wl = l * raw;
    wr = r * raw;
    if (T > 0)
    {
        tl = 0;
        tr = 0;
        for (v = 0; v < WA_V; v++)
        {
            if ((double) L->ve[v] > 0)
            {
                comb (L, v, l, r);
                tl += this->oL * (double) L->ve[v];
                tr += this->oR * (double) L->ve[v];
            }
        }
        c0 = std::sqrt (1 - T);
        c1 = std::sqrt (T);
        wl = wl * c0 + tl * c1;
        wr = wr * c0 + tr * c1;
    }
    L->w = (L->w + 1) & this->mask;
    if (L->band == 1)
    {
        wl = lp4 (L->xs, 0, wl, this->cLo);
        wr = lp4 (L->xs, 4, wr, this->cLo);
    }
    else
    {
        if (L->band == 3)
        {
            wl = hp4 (L->xs, 0, wl, this->cHi);
            wr = hp4 (L->xs, 4, wr, this->cHi);
        }
        else
        {
            if (L->band == 2)
            {
                wl = lp4 (L->xs, 8, hp4 (L->xs, 0, wl, this->cLo), this->cHi);
                wr = lp4 (L->xs, 12, hp4 (L->xs, 4, wr, this->cLo), this->cHi);
            }
        }
    }
    wl = svf (L->fs, 0, wl, (double) L->fk[0], (double) L->fk[1], (double) L->fk[2]);
    wr = svf (L->fs, 2, wr, (double) L->fk[0], (double) L->fk[1], (double) L->fk[2]);
    wl *= L->rg;
    wr *= L->rg;
    L->gsm += (L->ge - L->gsm) * 0.02;
    L->lfz += (L->lfv - L->lfz) * 0.01;
    am = (1 - L->depth + L->depth * L->val) * L->gsm * (1 - L->lfa * (0.5 - 0.5 * L->lfz)) * L->gate * L->fd * L->lev * WA_BG[L->band] * (1 - this->g.breathe * 0.85 * (1 - this->brv));
    fo = (double) this->fol[L->band];
    am *= L->follow >= 0 ? 1 - L->follow + L->follow * fo : 1 + L->follow * fo;
    if (L->chk > 0 && L->chk - 1 != L->i)
        am *= 1 - L->cha * this->L[L->chk - 1].sf;
    mid = (wl + wr) * 0.5;
    sd = (wl - wr) * 0.5 * L->width;
    an = (L->pan + 1) * 0.78539816;
    this->oL = (mid + sd) * am * std::cos (an) * 1.41421356;
    this->oR = (mid - sd) * am * std::sin (an) * 1.41421356;
}

void WAEngine::process (const float* iL, const float* iR, float* oL, float* oR, int n)
{
    int o = 0;
    for (o = 0; o < n; o += 128)
        block (iL, iR, oL, oR, o, std::min<int> (128, n - o));
}

void WAEngine::block (const float* iL, const float* iR, float* oL, float* oR, int off, int n)
{
    bool run = false;
    int q = 0, i = 0, j = 0, fo = 0, z = 0;
    double sr = 0, bpf = 0, l = 0, r = 0, x = 0, a = 0, mo = 0, beats = 0, nl = 0, nr = 0, fw = 0, fy = 0;
    Globals* g = nullptr;
    float* bl = nullptr;
    float* br = nullptr;
    float* cl = nullptr;
    float* cr = nullptr;
    Fx* fx = nullptr;
    float* m = nullptr;
    Layer* L = nullptr;
    float* e = nullptr;
    Filter* F = nullptr;
    sr = this->sr;
    g = &this->g;
    bpf = this->bpm / 60 / sr;
    this->att = 1 - std::exp (-1 / (0.004 * sr));
    this->cF = 1 - std::exp (-1 / (0.003 * sr));
    this->cS = 1 - std::exp (-1 / (0.2 * sr));
    this->cR = 1 - std::exp (-1 / (0.07 * sr));
    this->dmp = std::exp (-1 / (0.09 * sr));
    this->gld = 1 - std::exp (-16 / (0.055 * sr));
    bl = this->bl;
    br = this->br;
    cl = this->cl;
    cr = this->cr;
    fx = &this->fx;
    m = this->mb;
    for (j = 0; j < n; j++)
    {
        run = this->playing || this->held > 0;
        this->inp.run (this->pos * bpf, this->bpm, this->playing, (i32 (this->clock) & 15) == 0);
        this->file.run (this->pos * bpf, this->playing);
        l = ((double) iL[off + j] + this->inp.oL + this->file.oL) * g->inG;
        r = ((double) iR[off + j] + this->inp.oR + this->file.oR) * g->inG;
        a = std::abs (l) > std::abs (r) ? std::abs (l) : std::abs (r);
        if (a > (double) m[4])
            m[4] = (float) a;
        mo = (l + r) * 0.5;
        this->ef = a > this->ef ? a : this->ef * this->relF;
        this->es += (a - this->es) * this->slowC;
        if (this->hold > 0)
            this->hold--;
        else
        {
            if (this->ef > g->thr && this->ef > this->es * 2.2)
            {
                trigger (1);
                this->hold = i32 (sr * 0.09);
            }
        }
        e = this->env;
        for (i = 0; i < 4; i++)
        {
            x = i == 0 ? a : i == 1 ? lp4 (this->xi, 0, mo, this->cLo) : i == 2 ? lp4 (this->xi, 8, hp4 (this->xi, 4, mo, this->cLo), this->cHi) : hp4 (this->xi, 12, mo, this->cHi) * 2;
            x = std::abs (x);
            e[i] = (float) (x > (double) e[i] ? (double) e[i] + (x - (double) e[i]) * 0.02 : (double) e[i] * this->relE);
            x = (double) e[i] / (g->thr * 2);
            x = x > 1 ? 1 : x;
            this->fol[i] = (float) ((double) this->fol[i] + (x - (double) this->fol[i]) * 0.02);
        }
        run = this->playing || this->held > 0;
        beats = this->pos * bpf;
        nl = 0;
        nr = 0;
        this->chn.bpm = this->bpm;
        this->chn.run (l, r);
        this->iL = this->chn.tl;
        this->iR = this->chn.tr;
        l = this->chn.ol;
        r = this->chn.or_;
        this->bt = beats;
        if ((i32 (this->clock) & 15) == 0)
            this->brv = 0.5 - 0.5 * std::cos (6.2831853 * std::fmod (beats / g->bcyc + 0.12, 1));
        for (q = 0; q < WA_L; q++)
        {
            L = &this->L[q];
            layer (L, beats, bpf, run);
            dly (L);
            rvb (L);
            nl += this->oL;
            nr += this->oR;
            L->msq += (this->oL * this->oL + this->oR * this->oR) * 0.5;
            x = std::abs (this->oL) + std::abs (this->oR);
            L->ef += (x - L->ef) * this->cF;
            L->es += (x - L->es) * this->cS;
            if (L->eh > 0)
                L->eh--;
            else
            {
                if ((L->ef > L->es * 2 && L->ef > 0.008) || (L->val > 0.5 && L->pvl <= 0.5 && L->ef > 0.004))
                {
                    L->eh = i32 (sr * 0.12);
                    trigger (3 + q);
                }
            }
            L->pvl = L->val;
            x = L->lev > 0 ? L->ef / (0.12 * L->lev) : 0;
            x = x > 1 ? 1 : x;
            L->sf += (x - L->sf) * (x > L->sf ? this->cF : this->cR);
        }
        if (g->heat > 0)
        {
            nl = std::tanh (nl * this->hk) * this->hg;
            nr = std::tanh (nr * this->hk) * this->hg;
        }
        l *= g->dry;
        r *= g->dry;
        nl *= g->noise;
        nr *= g->noise;
        if (fx->to != 0)
        {
            nl += l;
            nr += r;
            l = 0;
            r = 0;
        }
        bl[j] = (float) nl;
        br[j] = (float) nr;
        cl[j] = (float) l;
        cr[j] = (float) r;
        this->clock++;
        if (run)
            this->pos++;
    }
    this->chn.flush ();
    if (fx->order != 0)
    {
        fxSky (bl, br, n);
        fxTape (bl, br, n);
    }
    else
    {
        fxTape (bl, br, n);
        fxSky (bl, br, n);
    }
    F = &this->flt;
    fo = g->cutoff < 19900 ? 1 : 0;
    if (fo != 0 && F->on == 0)
        fill (F->s, 0);
    for (j = 0; j < n; j++)
    {
        l = (double) cl[j];
        r = (double) cr[j];
        nl = (double) bl[j];
        nr = (double) br[j];
        F->on += (fo - F->on) * 0.004;
        if (! (fo != 0) && F->on < 0.0001)
            F->on = 0;
        if (F->on > 0)
        {
            if ((F->c++ & 15) == 0)
            {
                F->lc += (std::log (std::max<double> (20, std::min<double> (g->cutoff, sr * 0.45))) - F->lc) * 0.03;
                F->k += (0.765 * std::pow (0.06, std::max<double> (0, std::min<double> (1, g->reso))) - F->k) * 0.03;
                F->up += (1 - 0.4 * g->reso - F->up) * 0.03;
                F->all += (g->fall - F->all) * 0.03;
                F->g = std::tan (3.14159265 * std::exp (F->lc) / sr);
            }
            fw = nl + l * F->all;
            fy = vcf (F->s, 0, fw, F->g, F->k) * F->up;
            nl += (fy - fw) * F->on;
            fw = nr + r * F->all;
            fy = vcf (F->s, 4, fw, F->g, F->k) * F->up;
            nr += (fy - fw) * F->on;
        }
        l = (l + nl) * g->outG;
        r = (r + nr) * g->outG;
        x = std::abs (l);
        if (x > 0.8)
            l = (l > 0 ? 1 : -1) * (0.8 + 0.2 * std::tanh ((x - 0.8) / 0.2));
        x = std::abs (r);
        if (x > 0.8)
            r = (r > 0 ? 1 : -1) * (0.8 + 0.2 * std::tanh ((x - 0.8) / 0.2));
        if (l != l || r != r)
        {
            l = 0;
            r = 0;
            reset ();
        }
        oL[off + j] = (float) l;
        oR[off + j] = (float) r;
        m[0] = (float) ((double) m[0] + l * l);
        m[1] = (float) ((double) m[1] + r * r);
        l = std::abs (l);
        r = std::abs (r);
        if (l > (double) m[2])
            m[2] = (float) l;
        if (r > (double) m[3])
            m[3] = (float) r;
        if (++this->bc >= 1024)
        {
            this->bc = 0;
            m[0] = (float) std::sqrt ((double) m[0] / 1024);
            m[1] = (float) std::sqrt ((double) m[1] / 1024);
            m[5] = (float) this->trigs;
            m[6] = (float) (double) this->fol[0];
            m[7] = (float) (run ? this->pos * bpf : -1);
            for (q = 0; q < WA_L; q++)
            {
                L = &this->L[q];
                z = 8 + q * 8;
                m[z] = (float) L->ph;
                m[z + 1] = (float) L->val;
                m[z + 2] = (float) L->tv;
                m[z + 3] = (float) L->pv;
                m[z + 4] = (float) std::sqrt (L->msq / 1024);
                m[z + 5] = (float) L->gate;
                m[z + 6] = (float) L->gv;
                m[z + 7] = (float) L->lfv;
                L->msq = 0;
            }
            z = 8 + WA_L * 8;
            m[z] = (float) (fx->tape.e.pk * fx->tape.f);
            m[z + 1] = (float) (fx->tape.f > 0 ? fx->tape.e.speed () : 0);
            m[z + 2] = (float) (fx->sky.e.peak * fx->sky.f);
            m[z + 3] = (float) this->brv;
            m[z + 4] = (float) (this->file.f > 0 ? this->file.pos : -1);
            fx->tape.e.pk = 0;
            fx->sky.e.peak = 0;
            send ();
        }
    }
}

void WAEngine::reset ()
{
    int i = 0;
    for (i = 0; i < WA_L; i++)
    {
        clearLayer (&this->L[i]);
        this->L[i].val = 0;
    }
    this->fx.tape.re = true;
    this->fx.sky.re = true;
    this->fx.tape.f = 0;
    this->fx.sky.f = 0;
    fill (this->flt.s, 0);
}

Analysis waAnalyse (const std::vector<float>& l, const std::vector<float>& r, double sr, double near_)
{
    double dur = 0, hop = 0, fps = 0, F = 0, i = 0, k = 0, x = 0, lp = 0, e0 = 0, e1 = 0, p0 = 0, p1 = 0, m = 0, v = 0, mx = 0, best = 0, bs = 0, b = 0, fd = 0, y = 0, gs = 0, gb = 0, D = 0, ds = 0, T = 0, w = 0, a1 = 0, a2 = 0, a0 = 0, st = 0, bc = 0, mc = 0, mp = 0, sx = 0, sy = 0, sxy = 0;
    int N = 0, j = 0, fit = 0, n = 0, W = 0, z = 0, tot = 0, c = 0;
    std::vector<float> o;
    Analysis res;
    std::vector<float> s;
    std::vector<float> ac;
    double C[12] {};
    std::vector<float> B;
    res.bpm = near_; res.dur = l.size() / sr;
    N = (int) l.size();
    dur = N / sr;
    hop = jsround (sr / 200);
    fps = sr / hop;
    F = std::min<double> (std::floor (N / hop), std::floor (120 * fps));
    o.assign ((size_t) (i32 (F)), 0);
    lp = 0;
    e0 = 0;
    e1 = 0;
    p0 = 0;
    p1 = 0;
    m = 0;
    for (i = 0; i < F; i++)
    {
        e0 = e1 = 0;
        for (j = 0; j < hop; j++)
        {
            x = (double) l[(size_t) (i32 (i * hop + j))] + (double) r[(size_t) (i32 (i * hop + j))];
            lp += (x - lp) * 0.025;
            e0 += lp * lp;
            x -= lp;
            e1 += x * x;
        }
        e0 = std::log (1e-5 + e0 / hop);
        e1 = std::log (1e-5 + e1 / hop);
        if (i != 0)
            o[(size_t) (i32 (i))] = (float) (std::max<double> (0, e0 - p0) + std::max<double> (0, e1 - p1));
        p0 = e0;
        p1 = e1;
        m += (double) o[(size_t) (i32 (i))];
    }
    m /= F;
    v = 0;
    for (i = 0; i < F; i++)
    {
        o[(size_t) (i32 (i))] = (float) ((double) o[(size_t) (i32 (i))] - m);
        v += (double) o[(size_t) (i32 (i))] * (double) o[(size_t) (i32 (i))];
    }
    s.assign ((size_t) (i32 (F)), 0);
    for (i = 1; i < F - 1; i++)
        s[(size_t) (i32 (i))] = (float) ((double) o[(size_t) (i32 (i - 1))] * 0.5 + (double) o[(size_t) (i32 (i))] + (double) o[(size_t) (i32 (i + 1))] * 0.5);
    v = 0;
    for (i = 0; i < F; i++)
        v += (double) s[(size_t) (i32 (i))] * (double) s[(size_t) (i32 (i))];
    mx = std::min<double> (F - 2, std::ceil (fps * 8.2));
    ac.assign ((size_t) (i32 (mx + 2)), 0);
    for (k = 1; k <= mx; k++)
    {
        x = 0;
        for (i = 0; i + k < F; i++)
            x += (double) s[(size_t) (i32 (i))] * (double) s[(size_t) (i32 (i + k))];
        ac[(size_t) (i32 (k))] = (float) (v > 0 ? x / v * F / (F - k) : 0);
    }
    auto at = [&] (double t) -> double
    {
        int q = 0;
        q = i32 (t);
        return q < mx ? (double) ac[(size_t) (q)] + ((double) ac[(size_t) (q + 1)] - (double) ac[(size_t) (q)]) * (t - q) : 0;
    };
    auto score = [&] (double b, int K) -> double
    {
        int q = 0, c = 0;
        double t = 0, y = 0;
        t = 60 / b * fps;
        y = 0;
        c = 0;
        for (q = 1; q <= K; q++)
        {
            if (q * t < mx && F - q * t > F * 0.15)
            {
                y += at (q * t);
                c++;
            }
        }
        return c != 0 ? y / c : 0;
    };
    best = 0;
    bs = -1;
    for (b = 62; b < 190; b *= 1.004)
    {
        x = std::log (b / 112) / LN2_;
        x = score (b, 8) * std::exp (-0.5 * x * x / 0.55);
        if (x > bs)
        {
            bs = x;
            best = b;
        }
    }
    res.sure = bs > 0.1;
    b = best;
    bs = -1;
    for (x = b * 0.992; x < b * 1.008; x += 0.02)
    {
        k = score (x, 16);
        if (k > bs)
        {
            bs = k;
            best = x;
        }
    }
    fit = 0;
    fd = 1;
    if (dur < 45 && res.sure)
    {
        gs = 0;
        gb = 0;
        for (j = 1; j <= 128; j = j < 4 ? j * 2 : j + 4)
        {
            b = j * 60 / dur;
            if (b < 55 || b > 200)
                continue;
            x = std::log (b / 112) / LN2_;
            y = score (b, 8) * std::exp (-0.5 * x * x / 0.55) * ((j & (j - 1)) == 0 ? 1.4 : 1);
            if (y > gs)
            {
                gs = y;
                gb = b;
            }
        }
        x = std::log (best / 112) / LN2_;
        if (gs > 0.85 * score (best, 8) * std::exp (-0.5 * x * x / 0.55))
            best = gb;
    }
    if (dur < 45)
    {
        for (j = 1; j <= 128; j = j < 4 ? j * 2 : j + 4)
        {
            b = j * 60 / dur;
            if (b < 55 || b > 200)
                continue;
            if (res.sure)
                y = std::abs (b / best - 1);
            else
                y = std::abs (std::log (b / near_)) * 0.03 + (j % 8 != 0 ? 0.004 : 0);
            if (y < fd)
            {
                fd = y;
                fit = j;
            }
        }
    }
    if ((fit != 0 && fd < 0.02) || (fit != 0 && ! res.sure))
    {
        b = fit * 60 / dur;
        res.beats = fit;
        y = jsround (best);
        if (res.sure && std::abs (best / b - 1) > 0.004 && std::abs (y / best - 1) < 0.004)
            b = y;
        res.bpm = b;
        for (i = 0; i < N && i < sr * 0.08 && std::abs ((double) l[(size_t) (i32 (i))]) + std::abs ((double) r[(size_t) (i32 (i))]) < 0.0006; i++)
            ;
        res.off = i < sr * 0.08 && i > sr * 0.005 && fit * 60 / b * sr + i <= N + sr * 0.01 ? i / sr : 0;
    }
    else
    {
        y = jsround (best);
        if (std::abs (y / best - 1) < 0.003)
            best = y;
        res.bpm = best;
        k = 60 / best * fps;
        bs = -1e9;
        for (j = 0; j < k; j++)
        {
            x = 0;
            for (i = j; i < F; i += k)
                x += atOr0 (s, jsround (i));
            if (x > bs)
            {
                bs = x;
                res.off = std::max<double> (0, (j - 0.6) / fps);
            }
        }
        x = (dur - res.off) * best / 60 + 0.05;
        res.beats = x >= 4 ? std::floor (x / 4) * 4 : std::max<double> (1, std::floor (x));
    }
    D = std::max<double> (1, jsround (sr / 11025));
    n = i32 (std::floor (N / D));
    W = 4096;
    ds = sr / D;
    T = std::min<double> (48, std::floor ((double) n / W));
    if (T < 1)
        return res;
    B.assign ((size_t) (W), 0);
    for (k = 0; k < T; k++)
    {
        st = std::floor (k * (n - W) / std::max<double> (1, T - 1));
        tot = 0;
        for (i = 0; i < W; i++)
        {
            x = 0;
            for (j = 0; j < D; j++)
                x += (double) l[(size_t) (i32 ((st + i) * D + j))] + (double) r[(size_t) (i32 ((st + i) * D + j))];
            B[(size_t) (i32 (i))] = (float) (x * (0.5 - 0.5 * std::cos (6.2831853 * i / W)));
        }
        for (z = 43; z < 84; z++)
        {
            w = 2 * std::cos (6.2831853 * 440 * std::pow ((double) 2, (double) (z - 69) / 12) / ds);
            a1 = a2 = 0;
            for (i = 0; i < W; i++)
            {
                a0 = (double) B[(size_t) (i32 (i))] + w * a1 - a2;
                a2 = a1;
                a1 = a0;
            }
            C[z % 12] += std::sqrt (std::sqrt (std::max<double> (0, a1 * a1 + a2 * a2 - w * a1 * a2)));
        }
    }
    bc = -1;
    mc = 0;
    for (i = 0; i < 12; i++)
        mc += C[i32 (i)] / 12;
    for (c = 0; c < 2; c++)
    {
        mp = 0;
        for (i = 0; i < 12; i++)
            mp += TAB_KEYS[c][i32 (i)] / 12;
        for (j = 0; j < 12; j++)
        {
            sx = sy = sxy = 0;
            for (i = 0; i < 12; i++)
            {
                x = C[i32 (std::fmod (i + j, 12))] - mc;
                y = TAB_KEYS[c][i32 (i)] - mp;
                sxy += x * y;
                sx += x * x;
                sy += y * y;
            }
            x = sx > 0 ? sxy / std::sqrt (sx * sy) : 0;
            if (x > bc)
            {
                bc = x;
                res.key = j;
                res.minor = c == 1;
            }
        }
    }
    sx = 0;
    for (i = 0; i < 12; i++)
        sx += (C[i32 (i)] - mc) * (C[i32 (i)] - mc);
    if (bc < 0.55 || std::sqrt (sx / 12) / mc < 0.12)
        res.key = -1;
    return res;
}
} // namespace wa
