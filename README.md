> **선행 연구 안내 (2026-12-26 추가).** x + 5y = z 의 4색 Rado 수 2001 은 이 저장소보다 먼저
> Takumi Ichikawa 가 발표했습니다 ("Four-colour Rado numbers of a(x - y) = bz: seven values with
> checked proofs", v2 2026-11-04, Zenodo doi:10.5281/zenodo.23933854, GitHub IchiTaku326/rado-ab).
> 그쪽의 x - y = 5z 는 (X, Y, Z) = (z, x, y) 로 바꾸면 x + 5y = z 와 같은 문제입니다.
>
> 이 저장소는 그 결과를 모르고 진행한 독립 계산이며, 값 2001 은 그쪽 결과와 겹칩니다.
>
> *Prior work.* The four-colour Rado number 2001 for x + 5y = z was published earlier by
> Takumi Ichikawa (Zenodo, doi:10.5281/zenodo.23933854, v2 2026-11-04; GitHub IchiTaku326/rado-ab)
> as R4 = 2001 for x - y = 5z, which is the same equation after (X, Y, Z) = (z, x, y).
> This repository is an independent computation made without knowledge of that work.

# x + 5y = z 의 4색 Rado 수는 2001

계산과 문서 작성에 AI Assistant를 사용함. (2026-12-23)

## 결과

**정리.** {1, …, 2000} 은 x + 5y = z 의 단색 해 없이 4색으로 칠할 수 있고, {1, …, 2001} 의 모든 4색 칠하기에는 단색 해 (x, y, z) 가 있습니다 (x, y, z 가 같아도 됨). 곧 T₆(4) = 2001 입니다.

T_k(r) 는 x + (k−1)y = z 의 r색 Rado 수이고, 하한 공식 N_r(k) = ((k−1)(k+1)^r + 1)/k 은 모든 r 에서 성립합니다. r = 4, k = 6 이면 N = (5 · 7⁴ + 1)/6 = 2001 이므로, 이 결과는 Khamseh–Safareh (arXiv 2611.01714) 의 열린 질문 (3) ("r ≥ 4 에서도 등호인가") 이 k = 6, r = 4 에서 등호로 성립함을 보입니다.

**선행 결과.** Chang–De Loera–Wesley, "Rado Numbers and SAT Computations" (arXiv 2210.03262, 2022) 는 R₄(x − y = az) 를 a ≤ 4 까지 (값 45, 171, 469, 1037) SAT 로 계산했습니다. x − y = az 는 이름만 바꾸면 x + ay = z 와 같으므로 T₃(4), T₄(4), T₅(4) 에 해당합니다. a = 5 (T₆(4)) 의 값은 그 논문과, 찾아본 다른 문헌에 없었습니다.

## 하한: 2000 까지 칠하기

`colourings/k6_r4_n2000.txt` (i 번째 숫자가 i 의 색). 재귀 구성으로 만듭니다: M₁ = k − 1 = 5, [1, 5] 를 한 색으로 칠하고, r색 칠하기 χ 가 [1, M] 에 있으면 s = kM + k − 1 에 대해 [1, M] 은 χ, [M+1, s] 는 새 색, [s+1, s+M] 은 χ(i − s) 로 칠합니다. M = 5 → 40 → 285 → 2000 이 됩니다.

```
python3 code/verify_colouring.py colourings/k6_r4_n2000.txt 5
```

## 상한: 2001 에서 불가능

**부호화** (`code/enc.py`, 함수 `cnf_prec`).
- v(i, c): 수 i 의 색이 c. 각 i 에 대해 (v(i,0) ∨ … ∨ v(i,3)).
- 각 해 x + 5y = z (z ≤ 2001) 와 각 색 c 에 대해 (¬v(x,c) ∨ ¬v(y,c) ∨ ¬v(z,c)).
- 값 순서 대칭 깨기: m(i, c) ⇔ "색 c 가 [1, i] 에 나옴", 색 c > 0 은 색 c − 1 이 앞에 나온 뒤에만 쓸 수 있음. 좋은 칠하기가 있으면 색 이름을 처음 나오는 순서대로 바꾼 칠하기가 모든 절을 만족하므로 건전합니다.
- `code/checkcnf.py` 가 허용되는 절을 처음부터 따로 만들어 CNF 의 모든 절 (1,629,612 개) 을 대조합니다.

**경우 나누기.**
- 경우 = 1, …, 8 의 색 배정 가운데 값 순서 조건을 지키고 1..8 안에 단색 해가 없는 것. 모두 1818 개.
- 15 분 안에 풀리지 않은 4 개 (00000111, 00001111, 00111111, 01111111) 는 9, 10 의 색까지 넣어 32 개로 다시 나눴습니다.
- 끝 경우 1846 개 각각은 기본 CNF 에 단위절 8 개 또는 10 개를 더한 식이고, CaDiCaL 1.9.5 로 풀어 DRAT 증명을 만든 뒤 바로 `drat2lrat` (앞에서부터 모든 보조정리가 RUP 인지 확인하며 LRAT 생성) → `lratcheck` (독립 LRAT 검사기) 로 검사했습니다. **1846 개 모두 UNSAT, 모두 검사 통과.**

**빠짐없음.** 기본 CNF 의 모델 M 에서 S_i = {c : v(i,c) 참} 이라 하고 c_i = max S_i 를 고르면, 값 순서 절 때문에 이 배정은 값 순서 조건을 지키고 (c ∈ S_i, c > 0 이면 어떤 j < i 에 c − 1 ∈ S_j), 단색 해 절 때문에 그 범위 안에 단색 해가 없습니다. 그러니 M 은 목록의 어떤 끝 경우의 단위절을 모두 만족하고, 그 경우의 UNSAT 증명에 걸립니다. `code/cover_check.py` 가 4⁸ 배정을 전수로 훑어 그런 배정이 정확히 1818 개이고, 나눈 경우의 자식이 정확히 그런 확장 전부이며, 모두 검사를 통과했는지 확인합니다.

## 검사 방법

```
python3 -m pip install python-sat==1.9.dev27        # CaDiCaL 1.9.5 포함
gcc -O2 -o code/drat2lrat code/drat2lrat.c
gcc -O2 -o code/lratcheck code/lratcheck.c

# 하한
python3 code/verify_colouring.py colourings/k6_r4_n2000.txt 5

# CNF 감사
xz -dk certificates/k6_r4_n2001.cnf.xz
python3 code/checkcnf.py certificates/k6_r4_n2001.cnf 2001 4 5

# 빠짐없음 (결과표 기준)
python3 code/cover_check.py cubes/results_k6_d8.jsonl 8 5 4

# 전체 재계산: 경우마다 풀이 + LRAT 검사, results.jsonl 에 기록 (중단 후 다시 실행하면 이어서 계산)
mkdir work && cd work
python3 ../code/driver.py 2001 4 5 ../cubes/cubes_n2001_d8.json 900 4
python3 ../code/cover_check.py results.jsonl 8 5 4
```

`cubes/results_k6_d8.jsonl` 의 각 줄은 [경우, 결과, 풀이 시간 (초), 검사 포함 시간 (초), DRAT 의 sha256] 입니다. 15 분을 넘긴 4 개는 [경우, "timeout", 900.1] 로 남아 있고, 그 자식 32 개가 따로 기록되어 있습니다. CaDiCaL 은 단일 스레드에서 결정적이라 같은 경우를 다시 풀면 같은 DRAT 이 나옵니다 (k = 3 통째 풀이와 이 저장소의 경우 01110230 에서 같은 해시가 재현됨을 확인). DRAT 파일 자체는 합쳐서 수백 GB 라 넣지 않았습니다.

## 계산 기록

| 항목 | 값 |
|---|---|
| 변수 / 절 (기본 CNF) | 16,008 / 1,629,612 |
| 끝 경우 | 1846 개 (1814 개 깊이 8 + 32 개 깊이 10) |
| 풀이 시간 합 | 77,615 초 (가장 긴 경우 704 초) |
| 검사 포함 시간 합 | 176,391 초 |
| 실제 걸린 시간 | 4 코어 클라우드 컴퓨터에서 약 13 시간 |

같은 식을 한 번에 풀면 일주일 정도로 추정되어 (k = 3, 4, 5 에서 34 초, 995 초, 25,624 초) 경우 나누기를 썼습니다.

## 파일

- `code/enc.py`: CNF 생성 (`cnf_prec`)
- `code/checkcnf.py`: CNF 독립 감사
- `code/cubes.py`, `code/solve1.py`, `code/driver.py`: 경우 나누기, 경우별 풀이와 검사
- `code/cover_check.py`: 빠짐없음 확인
- `code/drat2lrat.c`, `code/lratcheck.c`: DRAT → LRAT 변환 검사기, 독립 LRAT 검사기
- `code/lower.py`, `code/verify_colouring.py`: 하한 칠하기 생성·검사
- `colourings/k6_r4_n2000.txt`: 2000 까지 4색 칠하기
- `certificates/`: 기본 CNF (xz) 와 sha256
- `cubes/`: 경우 목록과 경우별 결과표
