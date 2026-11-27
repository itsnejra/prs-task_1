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
using namespace std;

const int SEED = 136;   // zadnje 4 cifre broja indeksa

const int TEST[23] = { 50, 12, 15, 21, 30, 31, 44, 40, 38, -10, -4,
                       0, 3, 9, 17, 26, 20, 22, 25, 27, 33, 36, 41 };

// Vraca i-to mjerenje: iz test niza ili iz funkcije iz zadatka.
int dajMjerenje(bool test, long long i, long long n)
{
    if (test) {
        return TEST[i];
    } else {
        return mjerenje(i, n, SEED);
    }
}

int main(int argc, char* argv[])
{
    // Da li je program pokrenut sa "test"?
    bool test = (argc > 1 && string(argv[1]) == "test");

    // Koliko ima mjerenja
    long long n;
    if (test) {
        n = 23;                       // test niz ima 23 mjerenja
    } else {
        n = broj_mjerenja(SEED);      // prava mjerenja, oko 50 miliona
    }

    auto t0 = chrono::steady_clock::now();      // pocetak mjerenja vremena

    int prethodno = dajMjerenje(test, 0, n);    // prvo mjerenje
    long long trenutniPocetak = 0, trenutnaDuzina = 1;   // rast koji upravo traje
    long long najPocetak = 0, najDuzina = 1;             // rekord do sada

    for (long long i = 1; i < n; i++) {
        int x = dajMjerenje(test, i, n);        // i-to mjerenje
        if (x > prethodno) {
            trenutnaDuzina++;                   // raste: brojac + 1
        } else {
            trenutniPocetak = i;                // ne raste: novi rast pocinje ovdje
            trenutnaDuzina = 1;
        }
        if (trenutnaDuzina > najDuzina) {       // novi rekord (strogo vece: kod jednakih ostaje raniji)
            najDuzina = trenutnaDuzina;
            najPocetak = trenutniPocetak;
        }
        prethodno = x;
    }

    double T1 = chrono::duration<double>(chrono::steady_clock::now() - t0).count();

    cout << "n = " << n << endl;
    cout << "Duzina = " << najDuzina << ", pocetak = " << najPocetak << endl;
    cout << "T1 = " << T1 << " s" << endl;
    return 0;
}
