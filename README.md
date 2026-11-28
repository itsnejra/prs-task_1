# Najduži period rasta temperature (MPI, C++)

Zadaća iz predmeta Paralelni računarski sistemi. Program nalazi najduži niz uzastopnih mjerenja u kojem je svako mjerenje strogo veće od prethodnog i ispisuje njegovu **dužinu** i **početak**. Kod jednakih dužina pobjeđuje manji početak.

| Fajl | Šta je |
|---|---|
| `serijski.cpp` | serijsko rješenje bez MPI-ja: jedan prolaz kroz sva mjerenja (Dio 1) |
| `paralelno.cpp` | MPI rješenje |
| [`POKRETANJE.md`](POKRETANJE.md) | uputa za build i pokretanje (Visual Studio + MS-MPI, Linux) i očekivani ispis |
| [`OBJASNJENJE.md`](OBJASNJENJE.md) | detaljno objašnjenje cijelog programa, dio po dio, sa primjerima |
| [`docs/serijski.md`](docs/serijski.md) | serijska verzija korak po korak na test nizu (otvara se ovdje na GitHubu) |
| [`docs/paralelno.md`](docs/paralelno.md) | paralelna verzija korak po korak na test nizu sa 3 procesa (otvara se ovdje na GitHubu) |
| [`docs/serijski.html`](docs/serijski.html) | serijska verzija interaktivno, sa animacijom (preuzmi i otvori u pregledniku) |
| [`docs/paralelno.html`](docs/paralelno.html) | paralelna verzija interaktivno, sa animacijom (preuzmi i otvori u pregledniku) |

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

## Rezultati

Seed 136, n = 50.000.039. Rezultat: dužina 46, početak 25.000.006, isti u obje verzije i za svako p. Mjereno u Debug buildu na mom laptopu.

Serijska verzija: **T₁ = 1,327 s**.

| p | Tₚ | S = T₁ / Tₚ | E = S / p |
|---|---|---|---|
| 1 | 1,326 s | 1,00 | 1,00 |
| 2 | 0,633 s | 2,10 | 1,05 |
| 4 | 0,327 s | 4,05 | 1,01 |
| 8 | 0,165 s | 8,03 | 1,00 |

Ubrzanje je skoro idealno (S ≈ p, E ≈ 1): procesi rade potpuno nezavisno, a komunikacija su samo 3 kolektivne operacije na kraju, svaka sa jednim brojem. E malo iznad 1 je posljedica razlika u mjerenju vremena između pokretanja.

## Može li bolje?

Da. Ova verzija izračuna sva mjerenja, samo podijeljena na p procesa. Bolji algoritam preskače dijelove niza: ako je najbolji period do sada dužine L, provjerava se prozor od L + 1 mjerenja od kraja, i na prvom padu se skače. Procesi povremeno razmijene najdužu dužinu sa `MPI_Allreduce`. Tako se izračuna samo oko 7 % mjerenja (donja granica je oko 2 / L, za L = 46 oko 4,3 %).
