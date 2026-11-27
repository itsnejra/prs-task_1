# Najduži period rasta temperature (MPI, C++)

Zadaća iz predmeta Paralelni računarski sistemi. Program nalazi najduži niz uzastopnih mjerenja u kojem je svako mjerenje strogo veće od prethodnog i ispisuje njegovu **dužinu** i **početak**. Kod jednakih dužina pobjeđuje manji početak.

| Fajl | Šta je |
|---|---|
| `serijski.cpp` | serijsko rješenje bez MPI-ja: jedan prolaz kroz sva mjerenja (Dio 1) |
| `paralelno.cpp` | MPI rješenje |
| [`OBJASNJENJE.md`](OBJASNJENJE.md) | detaljno objašnjenje cijelog programa, dio po dio, sa primjerima |
| [`docs/serijski.html`](docs/serijski.html) | serijska verzija liniju po liniju na test nizu (preuzmi i otvori u pregledniku) |
| [`docs/paralelno.html`](docs/paralelno.html) | paralelna verzija korak po korak (preuzmi i otvori u pregledniku) |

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

1. **Svako svoj komad.** Blok procesa je `[rank·n/p, (rank+1)·n/p)`. `mjerenje(i, n, seed)` daje i-to mjerenje bilo kome, pa se podaci ne šalju.
2. **Period pripada bloku u kojem počinje.** Ako niz na početku bloka još raste, to je rep tuđeg perioda i proces ga preskače (`prviPocetak`).
3. **Ista petlja kao serijska.** Proces vrti serijsku petlju od svog prvog perioda. Dok niz raste, ide i preko granice bloka. Kad bi novi period počeo u tuđem bloku, stane (`if (i >= b) break;`).
4. **Spajanje.** `MPI_Allreduce(MAX)` daje dužinu, a `MPI_Reduce(MIN)` najmanji početak među procesima koji imaju tu dužinu.

Vrijeme se mjeri od `MPI_Barrier` na početku do rezultata, a ispisuje se najsporiji proces (`MPI_Reduce` sa `MPI_MAX`).

## Rezultati (seed 136, n = 50.000.039)

Rezultat: dužina 46, početak 25.000.006, isti u obje verzije i za svako p. Najmanje vrijeme od 3 pokretanja, računar sa 2 jezgre (na drugom računaru vremena su drugačija).

| Verzija | p = 1 | p = 2 |
|---|---|---|
| Serijska (T₁) | 0,743 s | |
| Paralelna (Tₚ) | 0,707 s | 0,372 s |

Ubrzanje S = T₁ / Tₚ = 0,743 / 0,372 ≈ 2,0, efikasnost E = S / p ≈ 1,0.

## Može li bolje?

Da. Ova verzija izračuna sva mjerenja, samo podijeljena na p procesa. Bolji algoritam preskače dijelove niza: ako je najbolji period do sada dužine L, provjerava se prozor od L + 1 mjerenja od kraja, i na prvom padu se skače. Procesi povremeno razmijene najdužu dužinu sa `MPI_Allreduce`. Tako se izračuna samo oko 7 % mjerenja (donja granica je oko 2 / L, za L = 46 oko 4,3 %).
