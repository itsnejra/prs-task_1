// ===== Funkcije iz zadatka (black box, kopirano bez izmjena) =====
#include <cstdint>

static inline uint32_t mix(uint32_t x)
{
    x ^= x >> 16; x *= 0x7FEB352Du;
    x ^= x >> 15; x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

long long broj_mjerenja(int seed)
{
    return 50000001LL + 2 * (long long)(mix((uint32_t)seed ^ 0x5BD1E995u) % 50);
}

int mjerenje(long long i, long long n, int seed)
{
    static const uint32_t Q[2] = { 0x9E3779B9u, 0x85EBCA6Bu };
    static const uint32_t R[2] = { 0x1E3779B9u, 0x82EBCA6Bu };
    uint32_t s = mix((uint32_t)seed * 0x9E3779B1u + 0x7F4A7C15u);
    uint32_t v = mix((uint32_t)i ^ s);
    for (int e = 0; e < 2; e++) {
        uint32_t h = mix(s ^ Q[e]);
        long long d = 30 + s % 17 - e * (2 + (s >> 8) % 4);
        long long k = i - (long long)(((unsigned long long)n * (Q[e] ^ R[e])) >> 32) + d / 4 + (long long)(h % (d / 2));
        if (k >= 0 && k < d) return -250 + 7 * (int)k + (int)(v % 7);
        if (k == d) return -300;
    }
    return (int)(v % 550) - 200;
}

#include <iostream>
#include <string>
#include <chrono>
#include <climits>
using namespace std;

const int SEED = 136;   // zadnje 4 cifre broja indeksa (provjeri svoj!)

const int TEST[23] = { 50, 12, 15, 21, 30, 31, 44, 40, 38, -10, -4,
                       0, 3, 9, 17, 26, 20, 22, 25, 27, 33, 36, 41 };

// Preskakanje tudjeg repa: ako niz na pocetku bloka jos raste,
// taj period je poceo kod procesa lijevo. Vraca prvi indeks koji je pocetak perioda.
template <class F>
long long prviPocetak(F vr, long long lo, long long hi)
{
    long long s = lo;
    if (s == 0 || s >= hi) return s;
    int prije = vr(s - 1), x = vr(s);
    while (x > prije) {
        if (++s >= hi) return hi;              // cijeli blok je tudji rep
        prije = x;
        x = vr(s);
    }
    return s;
}

// Trazi periode koji POCINJU u [s, granica) i duzi su od praga.
// Period smije zavrsiti iza granice (sve do n).
// Kad nadje duzi period, zapamti ga i prag postane njegova duzina.
template <class F>
void trazi(F vr, long long& s, long long granica, long long n,
           long long& prag, long long& najDuz, long long& najPoc)
{
    while (s < granica && s + prag < n) {
        long long j = s + prag;                // zadnji element prozora duzine prag+1
        int desno = vr(j);
        while (j > s) {                        // idi unazad dok niz raste
            int lijevo = vr(j - 1);
            if (!(desno > lijevo)) break;      // pad izmedju j-1 i j
            desno = lijevo;
            j--;
        }
        if (j == s) {                          // cijeli prozor raste: nasli smo duzi period
            long long k = s + prag;
            int x = vr(k);
            while (k + 1 < n) {                // produzi naprijed koliko ide
                int y = vr(k + 1);
                if (!(y > x)) break;
                x = y; k++;
            }
            najDuz = k - s + 1;
            najPoc = s;
            prag = najDuz;
            s = k + 1;
        } else {
            s = j;                             // skok na mjesto pada
        }
    }
}

int main(int argc, char* argv[])
{
    bool test = (argc > 1 && string(argv[1]) == "test");
    long long n = test ? 23 : broj_mjerenja(SEED);

    long long izracunato = 0;
    auto vr = [&](long long i) -> int {
        izracunato++;
        return test ? TEST[i] : mjerenje(i, n, SEED);
    };

    auto t0 = chrono::steady_clock::now();
    long long s = 0, prag = 0, najDuz = 0, najPoc = LLONG_MAX;
    trazi(vr, s, n, n, prag, najDuz, najPoc);         // cijeli niz je jedan blok
    double T1 = chrono::duration<double>(chrono::steady_clock::now() - t0).count();

    cout << "n = " << n << endl;
    cout << "Duzina = " << najDuz << ", pocetak = " << najPoc << endl;
    cout << "Izracunato mjerenja: " << izracunato << " (" << 100.0 * izracunato / n << " %)" << endl;
    cout << "T1 = " << T1 << " s" << endl;
    return 0;
}
