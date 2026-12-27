# Fortress2 Blue Arcade — GBA 포트

사용자님이 제공한 macOS 앱 **Fortress2 Blue Arcade v1.03**을 개인용으로 즐길 수 있도록 Game Boy Advance 네이티브 ROM으로 옮긴 **플레이 가능한 데이메이크/팬 포트**입니다. x86_64 SDL2 실행 파일을 GBA에서 직접 실행하는 방식이 아니라, 원본 바이너리·리소스를 분석해 GBA ARM7TDMI에서 돌아가는 게임으로 다시 구현했습니다.

![네 가지 스테이지 테마](docs/screenshots/maps.png)

## 바로 실행

- **ROM:** [`dist/Fortress2BlueArcade.gba`](dist/Fortress2BlueArcade.gba) — 2 MiB, 유효한 GBA 카트리지 헤더(체크섬 `6B`, 타이틀 `F2BLUEARCADE`)
- SHA-256: `6adc4fc464f8f8ea9d298cf992a116fd50da8c6e42e00c9d828d7f0197d898d0`
- mGBA 0.10.5의 코어로 전체 플레이를 자동 검증했습니다.

```bash
# 이 환경에는 mGBA가 설치되어 있습니다.
mgba dist/Fortress2BlueArcade.gba
```

mGBA·VBA-M 등 GBA 에뮬레이터에서 ROM을 열어도 됩니다. 240×160 픽셀 아트이므로 **2× 또는 3× 정수 배율, nearest(픽셀) 필터**를 권장합니다. 실기 하드웨어에서는 검증하지 않았고, 세이브 파일도 사용하지 않습니다.

## 조작

| 화면 | 입력 | 동작 |
|---|---|---|
| 타이틀 | **A / START** | 캐릭터 선택으로 시작 |
| 캐릭터 선택 | **십자키 좌우·상하** | 12기체(6×2)와 `?` 랜덤 칸 이동 |
| 캐릭터 선택 | **A / START** | 확정 → NEW CHALLENGER 화면 → 배틀 |
| 캐릭터 선택 | **B** | 타이틀로 복귀 |
| 캐릭터 선택 | **L / R** | 배틀 테마 변경 (달빛 유적 → 노을 메사 → 별빛 다리 → 붉은 봉우리) |
| 배틀·내 턴 | **상 / 하** | 발사 각도 1°씩 올리기 / 내리기 (기체별 최대 각도 제한) |
| 배틀·내 턴 | **좌 / 우** | 지형을 따라 기체 이동. `Move` 게이지를 1px당 1 소모 |
| 배틀·내 턴 | **L / R** | 발사 파워를 5씩 내리기 / 올리기 (20~100) |
| 배틀·내 턴 | **A** | 일반탄 발사 |
| 배틀·내 턴 | **B** | 특수탄 발사. 턴 시작 기준 2발 보유, HUD 왼쪽 네 칸 중 앞 두 칸에 표시 |
| 배틀 | **START** | 일시정지 / 재개. 일시정지 중 **SELECT**는 타이틀로 복귀 |
| 결과 화면 | **A** | 다음 상대와 새 배틀 (누적 승수 유지) |
| 결과 화면 | **B** | 타이틀 |

파워는 턴이 시작될 때마다 65, 각도는 기체별 기본값(45° 또는 최대치)으로 초기화됩니다. 바람은 매 턴 `-9…+9` 범위에서 바뀝니다. 상대 COM은 현재 바람·지형·내 위치를 사용해 후보 각도/파워를 시뮬레이션하고 약간의 조준 오차를 더해 자동으로 포격합니다.

## 이 ROM에 들어간 것

- **원본 로스터 12기체**: 원본 캐릭터 선택 화면에서 실제 이름과 6개 능력치 막대 길이를 측정해 넣었습니다.
  `CATAPULT`, `CROSS BOW`, `CANNON`, `CARROT TANK`, `DUKE TANK`, `MISSILE`, `MULTI MISSLE`, `LASER TANK`, `MINE LANDER`, `ION ATTACKER`, `POSEIDON`, `SECWIND` (원본 표기 그대로).
- **원본 아트를 RGB555로 변환해 사용**
  - 타이틀·캐릭터 선택·NEW CHALLENGER·VICTORY·GAME OVER 삽화
  - 760×480 배경화 4종과 1200px급 지형 전경(원본 RIFF/ICS 프레임의 알파 실루엣으로 지면 높이 계산)
  - 캐릭터 선택 화면의 12개 기체 픽셀 그래픽을 투명 배경으로 추출(지상에서는 COM 쪽을 좌우 반전)
  - 원본 HUD 스킨 `FDAB6DD8`을 240×42로 축소한 뒤 실제 게이지·각도 바늘·바람 막대·기체 수를 덮어 그림
  - 로켓 `FDE648E4`, 18프레임 화염 폭발 `FE49711C`(프레임마다 원본 크기가 달라 각 프레임의 `w,h,offset`을 별도 보존)
- **게임플레이**
  - 타이틀 → 캐릭터 선택(랜덤 포함) → 라이벌 소개 → 턴제 포격 → 승리/패배 → 다음 라이벌 또는 타이틀
  - 기체별 최대 HP·이동력·일반탄/특수탄 위력·최대 발사각
  - Q16.16 고정소수점 탄도, 중력, 턴별 바람, 지형 충돌, 기체 직접 명중 판정, 범위 폭발 피해, 아군 피해(자폭 가능), 방어력 보정, 피해 팝업, 스크린에 그리는 궤적용 로켓과 폭발 애니메이션
  - 이동력과 2발의 특수탄, 일시정지 조작 안내, 4개 테마, CPU의 후보 궤적 탐색 AI
- **GBA 네이티브 구현**
  - ARM7TDMI ARM 코드, 자체 카트리지 헤더/`crt0`/링커 스크립트, RGB555 Mode 3(240×160×15bit), IWRAM에 핫 코드 복사, 32비트 정렬 복사, 5×7 아케이드 비트맵 폰트
  - **더블 섀도 프레임버퍼:** EWRAM의 76,800바이트 페이지 두 장에 각각 완성된 프레임을 그리고, VBlank에 32비트 DMA3로 VRAM에 한 번에 넘김. 표시 중인 VRAM과 그리는 중인 페이지를 분리해 배경·유닛·HUD가 반쯤 그려진 화면이 노출되지 않음
  - A·B·L·R·START·SELECT·십자키를 실제 GBA 키 레지스터에서 읽음

## 원본에서 확인한 기술 정보

- 앱 실행 파일: macOS x86_64 Mach-O, SDL2/SDL_mixer/SDL_image 계열 정적 링크, 320×240 게임 화면. 원본은 Rosetta 2로 실행해 타이틀·캐릭터 선택·상점·배틀·전차·무기·피해 연출을 직접 확인했습니다.
- [`Resource.zip`](Fortress2%20Blue%20Arcade.app/Contents/Resources/Resource.zip)을 풀면 파일 1,401개이며, 이 중 그래픽은 모두 **RIFF / ICS ANIH-FRAM** 애니메이션 1,322개(총 4,987프레임, 24bpp RLE)이고 나머지는 WAV 55개, Ogg Vorbis 24개입니다.
- 애니메이션은 `FRAM`마다 폭·높이가 다를 수 있고, 픽셀은 BGR 순서 RGB555 변환 전 24비트이며, 프레임 스트림은 4바이트 경계로 정렬됩니다. 원본 디코더 루틴을 정적 분석해 [`tools/extract_ics.py`](tools/extract_ics.py)로 독립 구현했고 1,322개 전부를 오류 없이 디코딩했습니다.
- 캐릭터 이름·능력치·타이틀·HUD 스킨·로켓·폭발·전경 ID 등 실제 사용한 자산 매핑은 [`assets/assets.manifest.json`](assets/assets.manifest.json), 생성된 높이맵은 [`src/stage_meta.h`](src/stage_meta.h), 폭발 프레임 메타데이터는 [`src/fx_meta.h`](src/fx_meta.h)에 있습니다.

## 검증

검증은 모두 **최종 ROM을 mGBA 0.10.5 코어에 로드해** 가상 버튼으로 진행했습니다. 소스의 버튼 테스트 자동화는 [`tools/playtest.py`](tools/playtest.py), 스테이지·특수탄 테스트는 [`tools/check_variants.py`](tools/check_variants.py), 연속 프레임 검사는 [`tools/check_render.py`](tools/check_render.py)입니다.

- **유닛 표시 회귀 검사:** 배틀 AIM 화면이 표시된 뒤 mGBA가 실제로 내보낸 연속 120개 디스플레이 프레임을 매 프레임 캡처했습니다. 120개 모두 최초 완성 프레임과 **바이트 단위로 동일**했고(고유 해시 1개), 왼쪽 1P와 오른쪽 COM 영역 모두 각각 245색·143색의 유닛 픽셀을 포함했습니다. 불완전하거나 유닛이 빠진 프레임은 0개였습니다. 결과: [`docs/render-report.json`](docs/render-report.json), 원본 프레임: [`docs/screenshots/11-shadow-render-proof.png`](docs/screenshots/11-shadow-render-proof.png).

- 전체 배틀: 타이틀 → CROSS BOW 선택 → 라이벌 소개 → 일시정지/재개 → 3라운드 → VICTORY → B로 타이틀 복귀. 결과: **1승, 3라운드 모두 명중**.

| 라운드 | 바람 | 입력 | 아군 피해→상대 HP | COM 반격→아군 HP |
|---|---:|---|---|---|
| 1 | +6 | 기본 각도 45°, L 두 번으로 파워 55 | 108 → 66 (−42) | 97 → 65 (−32) |
| 2 | +8 | 기본 각도 45°, L 두 번으로 파워 55 | 66 → 24 (−42) | 65 → 23 (−32) |
| 3 | +4 | 기본 각도 45°, L 두 번으로 파워 55 | 24 → 0 (−24, 격파) | — |

- 일시정지 오버레이 표시/해제 확인. 일시정지 중 SELECT를 누르면 타이틀로 돌아가는 경로가 구현되어 있습니다.
- 특수탄 B: 탄약 `2 → 1`, 발사체 비행 상태(`phase=2`) 진입 확인.
- L/R 숄더로 배틀 테마 0·1·2·3 각각 선택·렌더링 확인. 네 테마 모두 정상적인 완성 프레임을 캡처했습니다.
- 상·하 각도 +1°, R 파워 +5, 우 방향 이동 시 x·연료 변화 및 다음 턴 초기화, 지형·기체 충돌 시 HP 변화, COM 자동 발사/명중은 개발 중 레지스터 추적과 에뮬레이터 프레임으로 확인했습니다.
- 재현 가능한 전체 빌드: `make clean && make` 성공.

로그·리포트: [`docs/playtest.log`](docs/playtest.log), [`docs/test-report.json`](docs/test-report.json), [`docs/variants.log`](docs/variants.log), [`docs/variant-report.json`](docs/variant-report.json), [`docs/build.log`](docs/build.log).

| 타이틀 | 캐릭터 선택 | 배틀 준비 |
|---|---|---|
| ![](docs/screenshots/01-title.png) | ![](docs/screenshots/02-character-select.png) | ![](docs/screenshots/04-battle-ready.png) |

| COM 로켓 | 폭발·피해 | 승리 |
|---|---|---|
| ![](docs/screenshots/07-cpu-rocket.png) | ![](docs/screenshots/06-player-impact.png) | ![](docs/screenshots/09-victory.png) |

## 빌드·자산 재생성

```bash
make                 # src/ + assets/*.bin -> dist/Fortress2BlueArcade.gba
make clean && make   # 전체 재빌드
```

- 기본 빌드는 `arm-none-eabi-gcc`와 Python 3 표준 라이브러리만 사용합니다. 모든 생성 에셋이 [`assets/`](assets)에 들어 있어 원본 앱이 없어도 ROM을 다시 빌드할 수 있습니다.
- 에셋을 처음부터 다시 만들려면 Pillow·NumPy가 있는 Python과 `unzip`이 필요합니다. [`tools/build_assets.py`](tools/build_assets.py)는 원본 앱의 `Resource.zip`을 읽기 전용 입력으로 사용해 21개 RGB555 블롭과 메타 헤더를 다시 생성합니다.
- 로컬 테스트용 헤드리스 러너는 [`tools/mgba_run.c`](tools/mgba_run.c)이며 Homebrew mGBA의 `libmgba`에 링크되어 있습니다. `tools/bin/mgba_run`은 이 환경(arm64 macOS)에서 바로 쓰는 실행 파일입니다.

## 범위와 한계 (중요)

이 작품은 **원본의 모든 기능을 그대로 옮긴 완전 이식판이 아니라, 원본을 개인적으로 즐기기 위한 GBA 네이티브 팬 포트/데이메이크**입니다. GBA에는 32비트 x86 코드·SDL2·VGA급 24비트 아트·4,987프레임 애니메이션을 그대로 실행할 여력이 없으므로 다음과 같이 의도적으로 범위를 정했습니다.

- **구현됨:** 1인 vs COM 아케이드 배틀, 12개 원본 기체 선택과 능력치 차이, 랜덤 칸, 4개 스테이지 테마, 조준·이동·파워·바람·일반탄/특수탄·체력·폭발·승패·연속 도전, 일시정지 안내.
- **원본과 다른 부분:** 게임 로직·물리·피해 공식·AI는 원본 코드를 이식한 것이 아니라 관찰한 규칙을 바탕으로 새로 설계한 근사치입니다. 원본의 아이템 상점, 어트랙트/튜토리얼, 2P 플레이, 전체 맵·이벤트·모드, 원작 고유의 세부 밸런스는 이 빌드에 없습니다.
- **사운드 없음:** 원본 WAV/Ogg는 디코딩·분석 대상에는 포함되지만 최종 ROM에는 BGM·효과음 믹서를 넣지 않았습니다.
- **렌더링:** 240×160 Mode 3 소프트웨어 렌더링을 EWRAM 더블 섀도 버퍼로 완성한 뒤 VBlank DMA로 표시합니다. 초기 단일 VRAM 직접 렌더링에서 나타나던 유닛 누락·화면 찢어짐을 수정한 구조입니다. mGBA 기준 체감 갱신은 대략 18~20fps 수준이며, 새 장면이 아직 완성되지 않은 동안에는 직전의 완성 프레임이 그대로 유지됩니다.

원본 그래픽·캐릭터·이름의 권리는 원 저작권자에게 있습니다. 이 저장소의 새 GBA 구현은 제공된 개인 사본을 개인적으로 즐기기 위한 용도입니다.
