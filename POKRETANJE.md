# Uputa za pokretanje

Dva programa:

| Fajl | Šta je | Treba MPI? |
|---|---|---|
| `serijski.cpp` | serijska verzija (Dio 1) | ne |
| `paralelno.cpp` | MPI verzija (Dio 2 i 3) | da |

Oba fajla sadrže funkcije iz zadatka (`mix`, `broj_mjerenja`, `mjerenje`) bez izmjena. Seed je `SEED = 136` na vrhu fajla.

## Windows (Visual Studio + MS-MPI)

### Potrebno
- Visual Studio sa C++ (Desktop development with C++)
- [Microsoft MPI](https://learn.microsoft.com/en-us/message-passing-interface/microsoft-mpi): instalirati **oba** paketa, `msmpisetup.exe` (runtime, daje `mpiexec`) i `msmpisdk.msi` (SDK, daje `mpi.h` i `msmpi.lib`)

### Serijska verzija
1. New Project → Console App (C++), ubaciti sadržaj `serijski.cpp`.
2. Gore izabrati **x64**.
3. Build (Ctrl + Shift + B).

### Paralelna verzija
1. New Project → Console App (C++), ubaciti sadržaj `paralelno.cpp`.
2. Project → Properties, gore **Configuration: All Configurations**, **Platform: x64**:
   - C/C++ → General → Additional Include Directories: `$(MSMPI_INC);$(MSMPI_INC)\x64`
   - Linker → General → Additional Library Directories: `$(MSMPI_LIB64)`
   - Linker → Input → Additional Dependencies: dodati `msmpi.lib`
3. Build (Ctrl + Shift + B).

### Pokretanje
U PowerShellu, u folderu sa exe fajlovima (`x64\Debug` ili `x64\Release`):

```
.\Serijski.exe test
.\Serijski.exe

mpiexec -n 1 .\Paralelno.exe test
mpiexec -n 3 .\Paralelno.exe test
mpiexec -n 8 .\Paralelno.exe test

mpiexec -n 1 .\Paralelno.exe
mpiexec -n 2 .\Paralelno.exe
mpiexec -n 4 .\Paralelno.exe
mpiexec -n 8 .\Paralelno.exe
```

Ime exe fajla je ime projekta (npr. `ConsoleApplication1.exe`). U PowerShellu je obavezno `.\` ispred imena.

## Linux (Open MPI ili MPICH)

```
g++ -O2 -o serijski serijski.cpp
mpic++ -O2 -o paralelno paralelno.cpp

./serijski test
./serijski
mpiexec -n 3 ./paralelno test
mpiexec -n 4 ./paralelno
```

## Argumenti

- bez argumenta: prava mjerenja, n = `broj_mjerenja(136)` = 50.000.039
- `test`: test niz od 23 mjerenja iz zadatka
- broj procesa se zadaje sa `mpiexec -n p` (p od 1 do 8); program ga čita sa `MPI_Comm_size`

## Očekivani ispis

Test niz (`test`), za svako p od 1 do 8:
```
p = 3, n = 23
Duzina = 7, pocetak = 9
Tp = ... s
```

Prava mjerenja, serijska i paralelna za svako p:
```
p = 4, n = 50000039
Duzina = 46, pocetak = 25000006
Tp = ... s
```

Serijska ispisuje `T1`, a paralelna `Tp` (vrijeme najsporijeg procesa, `MPI_Reduce` sa `MPI_MAX`). Vrijeme na test nizu je zanemarivo i ne koristi se za ubrzanje.

## Izmjerena vremena

Debug build, laptop autorice, najmanje vrijeme od više pokretanja:

| p | Tₚ | S = T₁ / Tₚ | E = S / p |
|---|---|---|---|
| serijska | T₁ = 1,327 s | | |
| 1 | 1,326 s | 1,00 | 1,00 |
| 2 | 0,633 s | 2,10 | 1,05 |
| 4 | 0,327 s | 4,05 | 1,01 |
| 8 | 0,165 s | 8,03 | 1,00 |

Na drugom računaru i u Release buildu vremena su drugačija, a odnos S treba biti sličan.
