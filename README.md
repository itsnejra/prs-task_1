# Najduži period rasta temperature (MPI, C++)

Zadaća iz predmeta Paralelni računarski sistemi. Program nalazi najduži niz uzastopnih mjerenja u kojem je svako mjerenje strogo veće od prethodnog i ispisuje njegovu **dužinu** i **početak**. Kod jednakih dužina pobjeđuje manji početak.

| Fajl | Šta je |
|---|---|
| `serijski.cpp` | serijsko rješenje bez MPI-ja: jedan prolaz kroz sva mjerenja (Dio 1) |
| `paralelno.cpp` | MPI rješenje |
| [`OBJASNJENJE.md`](OBJASNJENJE.md) | detaljno objašnjenje cijelog programa, dio po dio, sa primjerima |
| [`docs/serijski.html`](docs/serijski.html) | serijska verzija liniju po liniju na test nizu (preuzmi i otvori u pregledniku) |
| [`docs/objasnjenje.html`](docs/objasnjenje.html) | paralelna verzija korak po korak (preuzmi i otvori u pregledniku) |

Oba fajla sadrže funkcije `mix`, `broj_mjerenja` i `mjerenje` iz zadatka, bez izmjena. Seed je konstanta `SEED` na vrhu fajla.

## Pokretanje

```
serijski.exe              # pravi podaci
serijski.exe test         # test niz od 23 elementa
mpiexec -n 4 paralelno.exe
mpiexec -n 4 paralelno.exe test
```

Za test niz tačan rezultat je **dužina 7, početak 9**, za svako p od 1 do 8.

## Ideja

**Serijska verzija (Dio 1)** prolazi kroz sva mjerenja i pamti rast koji upravo traje i rekord. Ako je mjerenje veće od prethodnog, trenutni rast se produži za jedan, a ako nije, novi rast počinje na tom mjestu. Kad je trenutni rast strogo duži od rekorda, postaje novi rekord, pa kod jednakih dužina ostaje raniji početak.

**Paralelna verzija (Dio 2 i 3):**

1. **Svako računa svoje.** `mjerenje(i, n, seed)` daje i-to mjerenje bilo kome, pa se podaci ne šalju. Proces računa samo mjerenja koja mu trebaju.
2. **Period pripada bloku u kojem počinje.** Blok procesa je `[rank·n/p, (rank+1)·n/p)`. Ako niz na početku bloka još raste, to je rep tuđeg perioda i proces ga preskače (`prviPocetak`). Svoj zadnji period proces prati i preko granice bloka.
3. **Preskakanje.** Ako je najbolji period do sada dužine L, traži se samo period dužine L+1 ili više. Prozor od L+1 mjerenja se provjerava od kraja prema početku. Na prvom padu se skače tamo, jer nijedan period koji počinje prije pada ne može biti dovoljno dug (`trazi`).
4. **Dijeljenje praga.** Blok se obrađuje u 32 kruga. Poslije svakog kruga `MPI_Allreduce(MAX)` javi svima najduži nađeni period, pa svi preskaču više. Prag je `najduziSvih − 1`, da se nađu i periodi iste dužine.
5. **Spajanje.** `MPI_Allreduce(MAX)` daje dužinu, a `MPI_Reduce(MIN)` najmanji početak među procesima koji imaju tu dužinu.

Vrijeme se mjeri od `MPI_Barrier` na početku do rezultata, a ispisuje se najsporiji proces (`MPI_Reduce` sa `MPI_MAX`). Program ispisuje i koliko je mjerenja ukupno izračunato (`MPI_Reduce` sa `MPI_SUM`).

## Rezultati (seed 136, n = 50.000.039)

Rezultat: dužina 46, početak 25.000.006, isti u svim verzijama i za svako p. Najmanje vrijeme od 3 pokretanja, računar sa 2 jezgre (na drugom računaru vremena su drugačija).

| Verzija | Izračunato mjerenja | p = 1 | p = 2 |
|---|---|---|---|
| Serijska: jedan prolaz kroz sva mjerenja (T₁) | 100 % | 0,664 s | |
| Paralelna: proces 0 računa sve, pa `MPI_Scatterv` | 100 % | 0,994 s | 0,901 s |
| Paralelna: preskakanje + dijeljenje praga | 6,9 % / 7,9 % | 0,035 s | 0,021 s |

Ubrzanje u odnosu na serijsku verziju: S = T₁ / Tₚ = 0,664 / 0,021 ≈ 32 za p = 2. Ubrzanje je veće od p jer paralelna verzija koristi i bolji algoritam (preskakanje). Samo od paralelizacije, poređeno sa istim algoritmom na jednom procesu: 0,035 / 0,021 ≈ 1,7, efikasnost ≈ 0,83.

## Može li bolje?

Da bi se pokazalo da nema perioda dužine L+1, u svakih L+1 uzastopnih mjerenja treba naći bar jedan pad, a za to trebaju dva mjerenja. Donja granica je zato oko 2/L mjerenja: za L = 46 to je oko 4,3 %. Ovo rješenje računa oko 7 %, dakle blizu granice. Ubrzanje ograničava to što svaki proces počinje sa pragom 0, pa sa više procesa raste ukupan broj izračunatih mjerenja.
