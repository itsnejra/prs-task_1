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

#include <mpi.h>
#include <iostream>
#include <string>
#include <climits>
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

// Period pripada procesu u cijem bloku POCINJE.
// Ako niz na pocetku mog bloka jos raste, to je rep perioda koji je poceo lijevo:
// preskacem ga. Vraca indeks gdje pocinje moj prvi period.
long long prviPocetak(bool test, long long n, long long lo, long long hi)
{
    long long s = lo;
    if (s == 0) {
        return s;                              // P0 nema lijevog susjeda
    }
    int prije = dajMjerenje(test, s - 1, n);   // broj prije mog bloka
    int x = dajMjerenje(test, s, n);           // moj prvi broj
    while (x > prije) {                        // dok raste: tudji rep
        s++;
        if (s >= hi) {
            return hi;                         // cijeli blok je tudji rep
        }
        prije = x;
        x = dajMjerenje(test, s, n);
    }
    return s;
}

int main(int argc, char* argv[])
{
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    bool test = (argc > 1 && string(argv[1]) == "test");
    long long n;
    if (test) {
        n = 23;
    } else {
        n = broj_mjerenja(SEED);
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double t0 = MPI_Wtime();

    // 1) Moj blok [a, b)
    long long a = rank * n / size;
    long long b = (rank + 1) * n / size;

    // 2) Preskoci tudji rep na pocetku bloka
    long long s = prviPocetak(test, n, a, b);

    // 3) Ista petlja kao u serijskoj verziji, samo od s
    long long najPocetak = LLONG_MAX;   // nemam period
    long long najDuzina = 0;

    if (s < b) {
        int prethodno = dajMjerenje(test, s, n);
        long long trenutniPocetak = s;
        long long trenutnaDuzina = 1;
        najPocetak = s;
        najDuzina = 1;

        for (long long i = s + 1; i < n; i++) {
            int x = dajMjerenje(test, i, n);
            if (x > prethodno) {
                trenutnaDuzina++;                // period se nastavlja
            } else {
                if (i >= b) {
                    break;                       // novi period bi poceo u tudjem bloku: stajem
                }
                trenutniPocetak = i;             // novi period pocinje kod mene
                trenutnaDuzina = 1;
            }
            if (trenutnaDuzina > najDuzina) {
                najDuzina = trenutnaDuzina;
                najPocetak = trenutniPocetak;
            }
            prethodno = x;
        }
    }

    // 4) Najveca duzina (svi procesi je dobiju)
    long long duzina = 0;
    MPI_Allreduce(&najDuzina, &duzina, 1, MPI_LONG_LONG, MPI_MAX, MPI_COMM_WORLD);

    // 5) Najmanji pocetak medju periodima te duzine
    long long kandidat;
    if (najDuzina == duzina) {
        kandidat = najPocetak;
    } else {
        kandidat = LLONG_MAX;                    // nemam period te duzine
    }
    long long pocetak = 0;
    MPI_Reduce(&kandidat, &pocetak, 1, MPI_LONG_LONG, MPI_MIN, 0, MPI_COMM_WORLD);

    // 6) Vrijeme najsporijeg procesa
    double mojeVrijeme = MPI_Wtime() - t0;
    double Tp = 0;
    MPI_Reduce(&mojeVrijeme, &Tp, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    // 7) Ispis
    if (rank == 0) {
        cout << "p = " << size << ", n = " << n << endl;
        cout << "Duzina = " << duzina << ", pocetak = " << pocetak << endl;
        cout << "Tp = " << Tp << " s" << endl;
    }

    MPI_Finalize();
    return 0;
}
