# Objašnjenje programa: najduži period rasta (MPI)

Ovaj dokument prolazi kroz cijeli program, od pokretanja do ispisa. Uz svaki dio je kod, objašnjenje i primjer na test nizu iz zadatka.

Interaktivni prikazi (preuzmi i otvori u pregledniku): serijska verzija liniju po liniju [`docs/serijski.html`](docs/serijski.html), paralelna verzija korak po korak [`docs/objasnjenje.html`](docs/objasnjenje.html).

## Sadržaj

1. [Zadatak ukratko](#1-zadatak-ukratko)
2. [Pregled programa](#2-pregled-programa)
3. [Podaci: black box funkcije](#3-podaci-black-box-funkcije)
4. [Serijska verzija](#4-serijska-verzija)
5. [Paralelna verzija, dio po dio](#5-paralelna-verzija-dio-po-dio)
6. [Cijeli primjer: test niz sa 3 procesa](#6-cijeli-primjer-test-niz-sa-3-procesa)
7. [Zašto je rješenje tačno](#7-zašto-je-rješenje-tačno)
8. [Rezultati i ubrzanje](#8-rezultati-i-ubrzanje)
9. [Može li bolje?](#9-može-li-bolje)
10. [Pitanja i odgovori](#10-pitanja-i-odgovori)

---

## 1. Zadatak ukratko

Imamo n mjerenja temperature (oko 50 miliona). Tražimo **najduži niz uzastopnih mjerenja u kojem je svako strogo veće od prethodnog**, i ispisujemo njegovu **dužinu** i **početak**. Kod jednakih dužina pobjeđuje manji početak. Jedno mjerenje samo za sebe je period dužine 1.

Test niz (23 mjerenja):

| indeks | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| mjerenje | 50 | 12 | 15 | 21 | 30 | 31 | 44 | 40 | 38 | −10 | −4 | 0 | 3 | 9 | 17 | 26 | 20 | 22 | 25 | 27 | 33 | 36 | 41 |

U njemu postoje dva perioda dužine 7: od indeksa 9 (−10 … 26) i od indeksa 16 (20 … 41). Pobjeđuje raniji, pa je rezultat **dužina 7, početak 9**.

---

## 2. Pregled programa

```mermaid
flowchart TD
    A["MPI_Init, rank, size"] --> B["n = broj_mjerenja(SEED)<br/>ili 23 za test"]
    B --> C["MPI_Barrier, t0 = MPI_Wtime()"]
    C --> D["Moj blok [a, b)<br/>a = rank·n/size, b = (rank+1)·n/size"]
    D --> E["prviPocetak: preskoči rep<br/>perioda koji je počeo lijevo"]
    E --> F["Krug 1 … 32"]
    F --> G["trazi: periodi koji počinju<br/>do granice kruga, sa preskakanjem"]
    G --> H["MPI_Allreduce MAX:<br/>najduži period svih procesa"]
    H --> I["prag = max(prag, najduziSvih − 1)"]
    I -->|sljedeći krug| F
    I -->|zadnji krug| J["MPI_Allreduce MAX:<br/>najveća dužina"]
    J --> K["kandidat = moj početak<br/>ili LLONG_MAX"]
    K --> L["MPI_Reduce MIN na procesu 0:<br/>najmanji početak"]
    L --> M["MPI_Reduce MAX vremena,<br/>MPI_Reduce SUM izračunatih"]
    M --> N["Proces 0 ispisuje,<br/>MPI_Finalize"]
```

Ukratko:

1. **Svako računa svoje.** Podaci se ne šalju, jer svaki proces može sam izračunati bilo koje mjerenje.
2. **Period pripada bloku u kojem počinje.** Tako se svaki period broji tačno jednom.
3. **Preskakanje.** Traže se samo periodi duži od najboljeg do sada, pa se većina mjerenja nikad ne izračuna.
4. **Dijeljenje praga.** Procesi povremeno razmijene najdužu dužinu, pa svi preskaču više.
5. **Spajanje.** MAX dužine, pa MIN početka.

---

## 3. Podaci: black box funkcije

```cpp
long long broj_mjerenja(int seed);                 // vraća n (oko 50 miliona)
int mjerenje(long long i, long long n, int seed);  // vraća i-to mjerenje
```

Funkcije su kopirane iz zadatka bez izmjena. Najbitnije svojstvo: `mjerenje` je **čista funkcija**. Za isti `(i, n, seed)` uvijek vraća isti broj, i ne zavisi od toga ko je i kada poziva.

Posljedica: **svaki proces može sam izračunati bilo koje mjerenje**. Niz od 50 miliona vrijednosti zato nigdje ne postoji u memoriji i ne šalje se porukama. Računanje mjerenja je najskuplji dio programa, pa je cilj izračunati ih što manje.

U programu se mjerenje uvijek dobija preko male funkcije `vr`:

```cpp
long long izracunato = 0;
auto vr = [&](long long i) -> int {
    izracunato++;                                   // brojim koliko mjerenja sam izračunala
    return test ? TEST[i] : mjerenje(i, n, SEED);   // test niz ili prava mjerenja
};
```

- `vr(i)` vraća i-to mjerenje, iz test niza ili iz black box funkcije.
- `izracunato` broji pozive. Na kraju se ispisuje koliko je mjerenja stvarno izračunato.
- `[&]` znači da lambda koristi varijable iz okoline (`test`, `n`, `izracunato`) po referenci.

---

## 4. Serijska verzija

Serijska verzija (`serijski.cpp`) prolazi kroz **sva** mjerenja, kako zadatak traži za Dio 1. Interaktivni prikaz liniju po liniju: [`docs/serijski.html`](docs/serijski.html).

```cpp
int dajMjerenje(bool test, long long i, long long n)
{
    if (test) {
        return TEST[i];
    } else {
        return mjerenje(i, n, SEED);
    }
}
```

`dajMjerenje` vraća i-to mjerenje: iz test niza ili iz funkcije iz zadatka.

```cpp
int prethodno = dajMjerenje(test, 0, n);             // prvo mjerenje
long long trenutniPocetak = 0, trenutnaDuzina = 1;   // rast koji upravo traje
long long najPocetak = 0, najDuzina = 1;             // rekord do sada

for (long long i = 1; i < n; i++) {
    int x = dajMjerenje(test, i, n);
    if (x > prethodno) {
        trenutnaDuzina++;                   // raste: brojač + 1
    } else {
        trenutniPocetak = i;                // ne raste: novi rast počinje ovdje
        trenutnaDuzina = 1;
    }
    if (trenutnaDuzina > najDuzina) {       // novi rekord
        najDuzina = trenutnaDuzina;
        najPocetak = trenutniPocetak;
    }
    prethodno = x;
}
```

Na test nizu:

| i | x | x > prethodno? | trenutni rast (početak, dužina) | rekord (početak, dužina) |
|---|---|---|---|---|
| 1 | 12 | ne | (1, 1) | (0, 1) |
| 2–6 | 15, 21, 30, 31, 44 | da | (1, 2) … (1, 6) | (1, 2) … (1, 6) |
| 7 | 40 | ne | (7, 1) | (1, 6) |
| 8 | 38 | ne | (8, 1) | (1, 6) |
| 9 | −10 | ne | (9, 1) | (1, 6) |
| 10–14 | −4, 0, 3, 9, 17 | da | (9, 2) … (9, 6) | (1, 6) |
| 15 | 26 | da | (9, 7) | **(9, 7)** |
| 16 | 20 | ne | (16, 1) | (9, 7) |
| 17–22 | 22 … 41 | da | (16, 2) … (16, 7) | (9, 7) |

Na i = 22 rast od 16 dostigne dužinu 7, ali `7 > 7` nije tačno, pa ostaje početak 9: kod jednakih dužina pobjeđuje raniji.

Vrijeme se mjeri sa `std::chrono`, jer serijska verzija nema MPI. To je T₁ za računanje ubrzanja.

Paralelna verzija ne koristi ovu petlju, nego bržu funkciju `trazi` sa preskakanjem (5.4). To je poboljšanje iz Dijela 3.

## 5. Paralelna verzija, dio po dio

### 5.1 Pokretanje

```cpp
MPI_Init(&argc, &argv);
int rank, size;
MPI_Comm_rank(MPI_COMM_WORLD, &rank);
MPI_Comm_size(MPI_COMM_WORLD, &size);

bool test = (argc > 1 && string(argv[1]) == "test");
long long n = test ? 23 : broj_mjerenja(SEED);
```

- `mpiexec -n 4` pokrene 4 kopije programa. Svaka ima svoju memoriju i svoje varijable.
- `MPI_Init` ih poveže, `rank` je broj procesa (0 … size−1), `size` je broj procesa.
- `test` je tačno ako je program pokrenut sa argumentom `test`.
- `n` svaki proces izračuna **sam**, jer `broj_mjerenja(SEED)` daje isto svima. Zato ne treba `MPI_Bcast`.

### 5.2 Početak mjerenja i blok

```cpp
MPI_Barrier(MPI_COMM_WORLD);
double t0 = MPI_Wtime();

long long a = rank * n / size;
long long b = (rank + 1) * n / size;
```

- `MPI_Barrier` sačeka da svi stignu, pa svi počnu mjeriti od istog trenutka.
- Blok procesa je `[a, b)`: od `a` do `b − 1`. Kraj jednog bloka je početak sljedećeg, pa nema rupa ni preklapanja, i radi kad n nije djeljiv sa p. Blokovi se razlikuju najviše za 1 element.

Test niz, 3 procesa: P0 `[0, 7)`, P1 `[7, 15)`, P2 `[15, 23)`.

### 5.3 `prviPocetak`: preskakanje tuđeg repa

**Pravilo:** period pripada procesu u čijem bloku **počinje**. Ako niz na početku mog bloka još raste, to je nastavak (rep) perioda koji je počeo kod procesa lijevo, pa ga ja ne brojim.

```cpp
template <class F>
long long prviPocetak(F vr, long long lo, long long hi)
{
    long long s = lo;
    if (s == 0 || s >= hi) return s;        // blok na početku niza ili prazan blok
    int prije = vr(s - 1), x = vr(s);       // mjerenje lijevo od bloka i prvo moje
    while (x > prije) {                     // dok niz raste, to je tuđi rep
        if (++s >= hi) return hi;           // cijeli blok je tuđi rep
        prije = x;
        x = vr(s);
    }
    return s;                               // ovdje počinje moj prvi period
}
```

| Linija | Šta radi |
|---|---|
| `s = lo` | počinjem od početka bloka |
| `if (s == 0 …)` | blok procesa 0 počinje na 0, lijevo nema ničega; prazan blok nema šta raditi |
| `prije = vr(s − 1)` | proces sam izračuna mjerenje **lijevo** od svog bloka |
| `while (x > prije)` | ako niz raste, period je počeo lijevo, pa idem dalje |
| `return hi` | cijeli blok je rep: u mom bloku ne počinje nijedan period |
| `return s` | prvi indeks gdje niz ne raste je početak mog prvog perioda |

Primjer, test niz sa 3 procesa:

| Proces | Poređenje | Rezultat |
|---|---|---|
| P0 | blok počinje na 0 | s = 0 |
| P1 | vr(6) = 44, vr(7) = 40: 40 > 44? ne | s = 7 |
| P2 | vr(14) = 17, vr(15) = 26: 26 > 17? da, rep. vr(16) = 20: 20 > 26? ne | s = 16 |

Indeks 15 (26) je kraj perioda koji je počeo na 9, u bloku P1. Zato ga P2 preskače, a P1 će taj period pratiti preko granice.

### 5.4 `trazi`: preskakanje (srce rješenja)

**Ideja:** ako je najbolji period do sada dužine L (`prag`), zanima me samo period dužine **L + 1 ili više**. Gledam prozor od L + 1 mjerenja i provjeravam ga **od kraja prema početku**. Čim nađem pad, znam da nijedan period koji počinje prije tog pada ne može imati L + 1 elemenata, jer bi morao preći preko pada. Zato skočim direktno na mjesto pada, bez računanja onoga između.

```
prag L = 6, prozor od 7 mjerenja:   [ ?   ?   ?   ?   38  -10  -4 ]
provjera unazad:                                       ↑    ↑
-4 > -10? da.  -10 > 38? NE → pad.  Skok na -10. Četiri "?" se nikad ne izračunaju.
```

```cpp
template <class F>
void trazi(F vr, long long& s, long long granica, long long n,
           long long& prag, long long& najDuz, long long& najPoc)
{
    while (s < granica && s + prag < n) {
        long long j = s + prag;                // zadnji element prozora
        int desno = vr(j);
        while (j > s) {                        // idi unazad dok niz raste
            int lijevo = vr(j - 1);
            if (!(desno > lijevo)) break;      // pad između j-1 i j
            desno = lijevo;
            j--;
        }
        if (j == s) {                          // cijeli prozor raste: duži period
            long long k = s + prag;
            int x = vr(k);
            while (k + 1 < n) {                // produži naprijed, smije i iza granice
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
```

Linija po linija:

| Kod | Značenje |
|---|---|
| `long long& s`, `prag`, `najDuz`, `najPoc` | reference (`&`): funkcija mijenja varijable pozivaoca, pa se stanje čuva između krugova |
| `while (s < granica && s + prag < n)` | period mora **početi** prije granice ovog kruga, i do kraja niza mora biti mjesta za prag + 1 mjerenja |
| `j = s + prag; desno = vr(j)` | kreće se od **zadnjeg** elementa prozora |
| `while (j > s)` … `lijevo = vr(j − 1)` | idem ulijevo i poredim susjede |
| `if (!(desno > lijevo)) break` | nije strogo veće: našla sam pad između j − 1 i j |
| `desno = lijevo; j--` | raste, pa nastavljam ulijevo |
| `if (j == s)` | stigla sam do početka bez pada: **cijeli prozor raste**, period od s ima bar prag + 1 elemenata |
| `while (k + 1 < n)` … `k++` | produžim period naprijed koliko god raste. Smije preći granicu bloka, jer period pripada meni |
| `najDuz = k − s + 1; najPoc = s` | zapamtim novi najbolji period |
| `prag = najDuz` | od sada tražim samo još duže |
| `s = k + 1` | sljedeći period počinje odmah iza ovog |
| `else s = j` | u prozoru je pad: preskačem sve do njega |

`s` je uvijek početak nekog perioda (mjesto gdje niz ne raste), pa kad cijeli prozor raste, period zaista počinje na s.

Primjer: serijska verzija na test nizu (jedan blok, cijeli niz):

| Prozor | prag | Provjera unazad | Šta se desi |
|---|---|---|---|
| [0 … 0] | 0 | prozor od 1 mjerenja uvijek "raste" | produži: 12 > 50? ne. Period dužine 1, početak 0. prag = 1, s = 1 |
| [1 … 2] | 1 | 15 > 12 da | cijeli prozor raste. Produži: 21, 30, 31, 44, pa 40 > 44? ne. Dužina 6, početak 1. prag = 6, s = 7 |
| [7 … 13] | 6 | 9 > 3, 3 > 0, 0 > −4, −4 > −10 da, −10 > 38 ne | pad između 8 i 9: skok na s = 9. Indeks 7 se ne računa |
| [9 … 15] | 6 | 26 > 17, … , −4 > −10 sve da | cijeli prozor raste. Produži: 20 > 26? ne. Dužina 7, početak 9. prag = 7, s = 16 |
| [16 … 23] | 7 | 16 + 7 = 23 nije < 23 | nema mjesta za 8 mjerenja: kraj |

Period od 16 (dužina 7) se uopšte ne traži, jer tražimo samo **duže** od 7. Tako je pravilo "kod jednakih, raniji početak" ispunjeno samo od sebe.

### 5.5 Krugovi i dijeljenje praga

```cpp
long long s = prviPocetak(vr, a, b);
long long prag = 0, najDuz = 0, najPoc = LLONG_MAX;

for (int krug = 0; krug < KRUGOVA; krug++) {          // KRUGOVA = 32
    long long granica = a + (b - a) * (krug + 1) / KRUGOVA;
    trazi(vr, s, granica, n, prag, najDuz, najPoc);

    long long najduziSvih = 0;
    MPI_Allreduce(&najDuz, &najduziSvih, 1, MPI_LONG_LONG, MPI_MAX, MPI_COMM_WORLD);
    prag = max(prag, najduziSvih - 1);
}
```

**Problem bez krugova:** svaki proces kreće sa pragom 0 i preskače samo na osnovu svog najboljeg perioda. Ako jedan proces rano nađe dug period, ostali to ne znaju i preskaču malo. U testu je verzija bez krugova sa 2 procesa bila **sporija od serijske**.

**Rješenje:** blok se obrađuje u 32 dijela. Poslije svakog dijela:

1. `MPI_Allreduce` sa `MPI_MAX` da svima najdužu dužinu koju je bilo ko našao.
2. Svako postavi `prag = max(prag, najduziSvih − 1)`.

Zašto **−1**: tražimo periode dužine bar `najduziSvih`, **uključujući jednake**, jer jednak period kod mene može imati manji početak od onog koji je našao drugi proces. Prag `najduziSvih − 1` znači "traži duže od najduziSvih − 1", dakle dužine ≥ najduziSvih.

Ovo je ispravno jer je `najduziSvih` dužina **stvarno nađenog** perioda. Periodi kraći od nje ne mogu biti rješenje, pa ih smijemo preskočiti.

`najPoc = LLONG_MAX` (najveći `long long`) znači "nemam period". Takav kandidat gubi svako poređenje po početku.

### 5.6 Spajanje rezultata

```cpp
long long duzina = 0;
MPI_Allreduce(&najDuz, &duzina, 1, MPI_LONG_LONG, MPI_MAX, MPI_COMM_WORLD);

long long kandidat = (najDuz == duzina) ? najPoc : LLONG_MAX;
long long pocetak = 0;
MPI_Reduce(&kandidat, &pocetak, 1, MPI_LONG_LONG, MPI_MIN, 0, MPI_COMM_WORLD);
```

1. `MPI_Allreduce` sa `MPI_MAX`: svi saznaju najveću dužinu.
2. Svako ko ima period te dužine predlaže svoj početak, a ostali šalju `LLONG_MAX`.
3. `MPI_Reduce` sa `MPI_MIN` na procesu 0: najmanji početak među periodima najveće dužine.

Ovo radi jer je zbog pravila iz 5.3 rezultat svakog procesa **konačan**: svaki period je izbrojan tačno jednom, kod procesa u čijem bloku počinje.

### 5.7 Vrijeme i broj izračunatih mjerenja

```cpp
double mojeVrijeme = MPI_Wtime() - t0;
double Tp = 0;
MPI_Reduce(&mojeVrijeme, &Tp, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

long long ukupnoIzracunato = 0;
MPI_Reduce(&izracunato, &ukupnoIzracunato, 1, MPI_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD);
```

- Svaki proces izmjeri svoje vrijeme od Barrier-a. Uzima se **najduže** (MAX), jer program nije gotov dok ne završi najsporiji.
- `MPI_SUM` sabere koliko je mjerenja izračunao svaki proces.

### 5.8 Ispis

```cpp
if (rank == 0) {
    cout << "p = " << size << ", n = " << n << endl;
    cout << "Duzina = " << duzina << ", pocetak = " << pocetak << endl;
    cout << "Izracunato mjerenja: " << ukupnoIzracunato << " (" << 100.0 * ukupnoIzracunato / n << " %)" << endl;
    cout << "Tp = " << Tp << " s" << endl;
}
MPI_Finalize();
```

Ispisuje samo proces 0, jer samo on ima rezultat Reduce-a.

---

## 6. Cijeli primjer: test niz sa 3 procesa

Ovdje su 2 kruga umjesto 32, da se koraci mogu pratiti.

**Blokovi i prviPocetak**

| Proces | Blok | s poslije prviPocetak |
|---|---|---|
| P0 | [0, 7) | 0 |
| P1 | [7, 15) | 7 |
| P2 | [15, 23) | 16 (indeks 15 je tuđi rep) |

**Krug 0** (granice: P0 do 3, P1 do 11, P2 do 19). Procesi rade istovremeno:

| Proces | Prozor, prag | Šta se desi |
|---|---|---|
| P0 | [0 … 0], 0 | period dužine 1 od 0, prag 1 |
| P0 | [1 … 2], 1 | raste, produži do 6: dužina 6, početak 1, prag 6, s = 7 ≥ 3, kraj kruga |
| P1 | [7 … 7], 0 | 38 > 40? ne: dužina 1 od 7, prag 1, s = 8 |
| P1 | [8 … 9], 1 | −10 > 38? ne: pad, skok na 9 |
| P1 | [9 … 10], 1 | raste, produži: 0, 3, 9, 17, **26 (indeks 15, blok P2!)**, 20 > 26? ne. Dužina 7, početak 9, prag 7, s = 16 |
| P2 | [16 … 16], 0 | raste do 22: dužina 7, početak 16, prag 7, s = 23 |

Allreduce MAX: najduži su 6, 7, 7, pa svi dobiju 7. Prag: P0 = max(6, 6) = 6, P1 = 7, P2 = 7.

**Krug 1** (granice 7, 15, 23): svi već imaju s ≥ granica, nema posla.

**Spajanje**

| Proces | najDuz | najPoc | kandidat |
|---|---|---|---|
| P0 | 6 | 1 | LLONG_MAX |
| P1 | 7 | 9 | **9** |
| P2 | 7 | 16 | 16 |

Allreduce MAX daje 7, a Reduce MIN daje 9. Ispis: **Duzina = 7, pocetak = 9**.

---

## 7. Zašto je rješenje tačno

1. **Svaki period se broji tačno jednom.** Proces broji samo periode koji počinju u njegovom bloku (rep se preskače u `prviPocetak`), a period prati do kraja, i preko granice.
2. **Preskakanje ne gubi nijedan dovoljno dug period.** Ako u prozoru [s, s + prag] postoji pad između j − 1 i j, svaki period koji počinje u [s, j − 1] i ima prag + 1 elemenata morao bi sadržavati i j − 1 i j, a to je nemoguće.
3. **Prag iz drugih procesa je siguran.** `najduziSvih` je dužina stvarnog perioda, pa periodi kraći od nje ne mogu biti rješenje. Prag `najduziSvih − 1` i dalje nalazi periode iste dužine.
4. **Kod jednakih dužina pobjeđuje raniji.** Unutar procesa se period zamjenjuje samo strogo dužim, a između procesa Reduce MIN bira najmanji početak.

Provjereno: test niz daje 7 / 9 za p = 1 do 8. Za prave podatke paralelni rezultat je isti kao serijski za p = 1 do 8 i više seedova.

---

## 8. Rezultati i ubrzanje

Seed 136, n = 50.000.039. Rezultat: dužina 46, početak 25.000.006. Najmanje vrijeme od 3 pokretanja, računar sa 2 jezgre.

| Verzija | Izračunato mjerenja | p = 1 | p = 2 |
|---|---|---|---|
| Serijska: jedan prolaz kroz sva mjerenja | 100 % | 0,664 s | |
| Proces 0 računa sve, pa `MPI_Scatterv` | 100 % | 0,994 s | 0,901 s |
| Ovo rješenje | 6,9 % / 7,9 % | 0,035 s | 0,021 s |

- Serijska verzija (jedan prolaz kroz sva mjerenja): T₁ = 0,664 s.
- Ubrzanje sa p = 2: S = T₁ / Tₚ = 0,664 / 0,021 ≈ 32. Ubrzanje je veće od p jer paralelna verzija koristi i bolji algoritam (preskakanje).
- Samo od paralelizacije (isti algoritam, p = 1 naspram p = 2): 0,035 / 0,021 ≈ 1,7, efikasnost E ≈ 0,83.

Verzija u kojoj proces 0 računa sva mjerenja i dijeli ih sa Scatterv je sporija čak i od serijske: najskuplji dio radi samo jedan proces, a šalje se 200 MB podataka.

---

## 9. Može li bolje?

**Donja granica.** Da bi se pokazalo da u nekom dijelu niza nema perioda dužine L + 1, u svakih L + 1 uzastopnih mjerenja treba naći bar jedan pad, a za pad trebaju dva mjerenja. Svaki algoritam zato mora izračunati bar oko **2 / L** mjerenja. Za L = 46 to je oko **4,3 %**. Ovo rješenje računa oko 6,9 %, dakle najviše oko 1,5 puta iznad teoretskog minimuma.

**Šta ograničava ubrzanje.** Svaki proces počinje sa pragom 0 dok ne stigne prva razmjena, pa ukupan broj izračunatih mjerenja raste sa brojem procesa (7,9 % sa p = 2, 12,5 % sa p = 8). Tu je i mala cijena komunikacije za 32 kruga.

**Moguća poboljšanja.**
- Dinamička raspodjela posla (proces 0 dijeli male komade onome ko je slobodan, preko `MPI_Send` i `MPI_Recv`), korisna kad su blokovi nejednako teški.
- Spajanje sa `MPI_Reduce` je već po stablu (log p koraka), pa tu nema šta dobiti.

Ideja preskakanja je slična Boyer–Moore algoritmu za pretragu teksta: provjera počinje od kraja prozora, a na prvom neslaganju se skače.

---

## 10. Pitanja i odgovori

| Pitanje | Odgovor |
|---|---|
| Zašto se podaci ne šalju? | `mjerenje(i, n, seed)` svako može izračunati za bilo koje i, a slanje 50 miliona brojeva bi trajalo duže od računanja |
| Zašto n ne šaljem sa Bcast? | `broj_mjerenja(SEED)` svaki proces izračuna sam i dobije isto |
| Zašto period pripada bloku gdje počinje? | Svaki period se broji tačno jednom, pa je rezultat svakog procesa konačan i spajanje je samo MAX i MIN |
| Šta ako period prelazi granicu? | Proces čiji blok sadrži početak ga prati dalje i sam računa tuđa mjerenja. Proces desno taj rep preskoči u `prviPocetak` |
| Zašto provjera od kraja prozora? | Pad najbliži kraju daje najveći skok: sve prije njega se preskače bez računanja |
| Zašto je skok ispravan? | Svaki dovoljno dug period koji počinje prije pada morao bi preći preko pada |
| Zašto je prag najduziSvih − 1? | Da se nađu i periodi iste dužine, jer među njima pobjeđuje najmanji početak |
| Zašto krugovi? | Da i proces koji nije sam našao dug period preskače kao da jeste. Bez toga je p = 2 bilo sporije od serijske verzije |
| Kako je ispunjeno "kod jednakih, raniji"? | Unutar procesa se period zamjenjuje samo strogo dužim, a između procesa Reduce MIN bira najmanji početak |
| Šta je LLONG_MAX? | Najveći `long long`. Znači "nemam kandidata" i gubi svako poređenje u Reduce MIN |
| Radi li za n koji nije djeljiv sa p? | Da, granice su rank·n/p, a blokovi se razlikuju najviše za 1 |
| Zašto Barrier prije mjerenja? | Da svi procesi počnu mjeriti od istog trenutka |
| Zašto MAX za vrijeme? | Program je gotov tek kad završi najsporiji proces |
| Koje MPI funkcije koristim? | `MPI_Init`, `MPI_Comm_rank`, `MPI_Comm_size`, `MPI_Barrier`, `MPI_Wtime`, `MPI_Allreduce` (MAX), `MPI_Reduce` (MIN, MAX, SUM), `MPI_Finalize` |
