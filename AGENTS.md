# Web Game Platform PoC

이 저장소는 "웹에서 실행되는 게임 플랫폼"의 가능성을 검증하기 위한 Proof of Concept이다.

핵심 목표는 두 가지다.

1. 신뢰할 수 없는 게임 코드를 안전하게 호스팅할 수 있는가
2. 그 제약 안에서도 게임 개발자에게 충분히 매력적인 개발 경험을 제공할 수 있는가

## 문서 목적

이 문서는 앞으로의 설계와 구현에서 기준이 되는 요구사항 문서다.

이번 실험에서는 별도 문서가 반드시 필요한 경우가 아니면, 새로운 지침과 결정사항도 이 문서에 계속 누적한다.

아래 내용은 세 가지로 구분해서 읽는다.

* 확정된 방향
* 이번 PoC에서 검증할 가설
* 아직 결정되지 않은 열린 질문

## 문제 정의

플랫폼은 외부 게임 개발자가 작성한 웹 게임을 호스팅한다. 이 게임 코드는 기본적으로 신뢰하지 않는다.

플랫폼은 다음 조건을 동시에 만족해야 한다.

* 사용자는 브라우저에서 즉시 게임을 실행할 수 있어야 한다.
* 게임은 제한된 환경에서만 데이터 저장과 외부 통신을 수행해야 한다.
* 게임 개발자는 과도한 플랫폼 의존 없이 게임을 개발할 수 있어야 한다.
* 플랫폼은 향후 여러 게임을 수용할 수 있는 구조여야 한다.

## 확정된 방향

### 사용자 경험

사용자는 특정 게임 페이지에 접속해 웹 게임을 플레이할 수 있어야 한다.

사용자 상태는 두 가지를 모두 허용한다.

* 로그인한 상태로 플레이
* 로그인 없이 플레이

사용자 데이터가 외부로 전송될 수 있는 경우, 사용자는 그 사실을 명시적으로 인지하고 통제할 수 있어야 한다.

### 개발자 경험

게임 개발자는 `raylib.h`와 플랫폼 전용 C 라이브러리 `welib.h`를 사용해 게임을 작성할 수 있어야 한다.

게임 개발자가 다룰 수 있는 대상은 최소화한다.

* 수정 가능: 각 게임 디렉토리의 `main.c`, `manifest.toml`
* 플랫폼 소유: `welib.h`, `build_game.sh`, `raylib`, 엔트리포인트, 브라우저 브리지, 기타 빌드/런타임 구성

정적 자산은 다음 둘 중 하나의 방식으로 제공될 수 있다.

* 플랫폼에 업로드
* 외부 URL로 제공

### 플랫폼 방향

플랫폼은 게임 개발자에게 `welib`를 제공하고, 그 C 라이브러리가 동작하는 런타임과 백엔드를 함께 제공해야 한다.

플랫폼은 게임의 컴파일 결과물을 통제된 실행 환경에 넣어야 한다. 현재 전제는 브라우저의 `iframe` 기반 격리다.

플랫폼의 중요한 책임은 다음과 같다.

* 제한된 데이터 저장 수단 제공
* 제한된 외부 통신 수단 제공
* 로그인 상태 연계
* 사용자 동의가 필요한 데이터 반출 제어

## 이번 PoC에서 검증할 가설

이번 실험은 완성형 제품이 아니라, 아래 가설이 현실적으로 구현 가능한지 검증하는 데 집중한다.

### 가설 1. `welib`로 브라우저 기능을 통제할 수 있다

`welib`는 게임 코드가 직접 브라우저 API를 건드리지 않고도 필요한 기능을 사용할 수 있게 해야 한다.

최소 제공 기능:

* IndexedDB에 임시 데이터 저장
* 사용자의 로그인 상태 확인
* 사용자 데이터의 외부 반출 허용 여부 요청
* 허용된 경우에만 외부 API 호출 수행

### 가설 2. 게임 개발자는 `emscripten` 세부사항 없이 개발할 수 있다

`main.c` 작성 시 `emscripten/emscripten.h`를 직접 의식하지 않아도 되는 개발 흐름을 만들고 싶다.

이번 PoC의 검증 포인트:

* 게임 코드에서 플랫폼/빌드 종속 보일러플레이트를 감출 수 있는가
* 게임 개발자가 "테스트 가능한 상태인지" 빠르게 확인할 수 있는가

### 가설 3. 여러 게임으로 확장 가능한 구조를 만들 수 있다

현재 예시는 `./games/game1` 하나지만, 이후 `games/game2`, `games/game3`를 추가할 수 있어야 한다.

이번 PoC의 검증 포인트:

* 게임별 코드와 플랫폼 공통 코드의 경계 분리
* 게임 추가 시 복제 비용 최소화
* 빌드/배포 방식의 재사용성 확보

### 가설 4. Rust 워크스페이스로 공통 로직을 공유할 수 있다

플랫폼 서버와 Rust 공통 로직 사이에는 공유하고 싶은 타입과 계약이 생길 가능성이 높다.

다만 타겟이 다르다.

* 플랫폼 서버: `x86_64` 등 네이티브 타겟
* 브라우저 게임 런타임: Emscripten 기반 C 빌드

검증 질문:

* 공통 타입/프로토콜/검증 로직을 워크스페이스 크레이트로 안전하게 분리할 수 있는가
* 타겟 의존 코드를 경계 밖으로 밀어낼 수 있는가

## 역할별 요구사항

### 사용자 관점

* 웹 게임 페이지에 접속하면 바로 플레이할 수 있어야 한다.
* 로그인 여부와 무관하게 기본 플레이가 가능해야 한다.
* 외부 데이터 전송이 필요한 경우 명시적 동의 흐름이 있어야 한다.

### 게임 개발자 관점

* `main.c` 중심으로 게임을 작성할 수 있어야 한다.
* `raylib`와 `welib`만으로 기본 게임 기능을 구현할 수 있어야 한다.
* 빌드/테스트 준비 상태를 빠르게 확인할 수 있어야 한다.
* 플랫폼 내부 구조를 몰라도 게임 로직 개발을 진행할 수 있어야 한다.
* 개발자용 실행 환경은 웹 플랫폼을 최우선으로 가정한다.
* 게임 개발자가 직접 include해야 하는 플랫폼 헤더는 사실상 `welib.h` 하나여야 한다.

### 플랫폼 관점

* 신뢰할 수 없는 게임 코드를 격리된 환경에서 실행해야 한다.
* 게임이 허용된 저장/통신 경로만 사용하도록 유도하거나 강제해야 한다.
* 로그인 상태와 사용자 동의 상태를 게임 런타임에 연결해야 한다.
* 여러 게임을 수용할 수 있는 운영 구조를 준비해야 한다.

## 이번 단계의 산출물

이번 PoC에서 구현 대상으로 보는 항목은 다음 세 가지다.

### 1. 예시 게임

게임 개발자가 작성한 결과물이라고 가정하는 샘플 게임 코드.

현재 기준 디렉토리:

* `./games/game1`

### 2. 게임 호스팅 플랫폼

구현 방향:

* 언어: Rust
* 희망 스택: `actix-web`, `askama`
* 프론트엔드 방향: 복잡한 JS 프레임워크보다 단순 조합 선호
* 스타일 방향: Bootstrap 5 우선

### 3. 플랫폼 라이브러리 `welib`

요구사항:

* 게임 코드에서 사용할 수 있어야 한다.
* `./games/game1` 예시에 통합 가능해야 한다.
* 플랫폼 소유 C 라이브러리여야 한다.
* 브라우저 행위는 직접 실행보다 플랫폼에 요청하는 API 형태를 우선한다.

## 현재 준비된 초기 구조

현재 저장소에는 Rust workspace와 별도의 C 게임 런타임 골격을 둔다.

* `platform`: 서버 애플리케이션 시작점
* `weproto`: Rust 측 공통 계약 타입
* `game_platform/include/welib.h`: 게임 개발자 표면 헤더
* `game_platform/src/welib.c`: 플랫폼 소유 C 라이브러리 구현
* `game_platform/src/platform_main.c`: 플랫폼 소유 웹 엔트리포인트
* `game_platform/build_game.sh`: 공용 웹 빌드 스크립트
* `game_platform/new_game.sh`: 새 게임 scaffold 스크립트
* `vendor/raylib`: 공용 외부 라이브러리
* `games/<slug>/main.c`: 게임 개발자 편집 대상 게임 로직
* `games/<slug>/manifest.toml`: 게임 메타데이터와 플랫폼 정책 선언

이 구조의 목적은 "게임 로직", "플랫폼 소유 웹 런타임", "서버"를 분리하는 것이다.

## 게임 개발 분리 규약

플랫폼 개발과 게임 실험은 별도 흐름으로 취급한다.

게임 개발 작업의 기본 원칙:

* 공유 런타임 수정 없이 `games/<slug>/main.c`, `games/<slug>/manifest.toml`만 수정하는 것을 우선한다.
* 새 게임은 `bash game_platform/new_game.sh <slug>`로 만든다.
* 빌드는 `bash game_platform/build_game.sh <slug>`로 수행한다.
* 산출물은 `games/<slug>/dist/`에 생성된다.

게임 개발 작업에서 플랫폼 소유로 간주하는 경로:

* `platform/`
* `game_platform/build_game.sh`
* `game_platform/new_game.sh`
* `game_platform/include/welib.h`
* `game_platform/src/platform_main.c`
* `game_platform/src/welib.c`
* `vendor/raylib/`

게임 개발 작업 완료 시 확인해야 하는 항목:

* 변경 파일이 원칙적으로 `games/<slug>/main.c`, `games/<slug>/manifest.toml`에 한정되는가
* `bash game_platform/build_game.sh <slug>`가 통과하는가
* `games/<slug>/dist/index.html`이 생성되는가
* 플랫폼 호스팅 동작이 중요하다면 `/static/games/<slug>/dist/index.html` 경로를 실제로 확인했는가

저장소에는 이 흐름을 위한 Codex skill도 함께 둔다.

* `skills/poc1-game-dev/SKILL.md`

## 현재까지 확인된 실험 결과

* 현재 `game_platform/build_game.sh`처럼 `-sASYNCIFY`를 사용하는 웹 빌드에서는, `main.c`에서 `emscripten_set_main_loop()`를 직접 호출하지 않고도 플랫폼 소유 엔트리포인트를 통해 웹 빌드가 성립한다.
* `platform`은 현재 Actix + Askama 기반 최소 서버로 시작하며, 홈 카탈로그 페이지, 게임 상세 페이지, 게임 정적 산출물 서빙 경로를 갖는다.
* `platform`은 환경변수 기반 설정을 사용하며, `.env` 파일 로딩을 지원한다.
* `platform` 프론트엔드는 Bootstrap 기반 정적 자산을 플랫폼 소유 정적 디렉토리로 가져와 직접 CSS 작성 비중을 최소화한다.
* 게임 웹 산출물은 Emscripten 기본 데모 셸 대신 canvas 중심 커스텀 HTML 셸을 사용하도록 전환한다.
* `platform`은 실제 인증 연동 전 단계로, 랜덤 세션 ID 기반의 가짜 로그인 흐름을 제공할 수 있어야 한다.
* `platform`은 `games/<slug>/manifest.toml`를 읽어 카탈로그와 게임 상세 정책을 구성할 수 있어야 한다.
* `welib`는 Rust 라이브러리가 아니라 플랫폼 소유 C 라이브러리로 정리한다.
* `welib`의 브라우저 행위는 직접 수행보다 플랫폼에 요청하는 형태를 기본으로 하며, 동의가 필요한 요청은 플랫폼이 UI를 소유한다.
* 외부 `fetch`, `websocket` 접근은 게임 manifest에 선언된 허용 origin 범위 안에서만 시도할 수 있고, 사용자 동의가 선행되어야 한다.
* 로컬 저장 기능은 IndexedDB 기반으로 제공하되, 사용자 동의가 선행되어야 한다.
* 게임은 IndexedDB 데이터베이스 이름이나 object store를 직접 지정하지 않는다. 플랫폼 런타임이 현재 게임 slug와 현재 actor/session을 기준으로 저장소를 분리해 다른 게임의 저장소를 침범하지 않게 해야 한다.
* 사운드 볼륨, 전체화면, 게임 표시 크기 같은 편의 기능은 사용자 UI에서 직접 제어할 수 있어야 하며, 게임도 `welib`를 통해 동일 기능을 요청할 수 있다.
* 편의 기능의 최종 적용은 플랫폼 런타임이 소유한다. 게임 요청은 브라우저 정책상 실패할 수 있으며, 특히 전체화면은 사용자 제스처 안에서 호출되어야 한다.
* iframe은 `allow-same-origin` 없이 `allow-scripts` 중심으로 격리한다. 이번 PoC에서는 실제 별도 origin 대신 path 구분을 가상 origin 경계로 가정하되, 게임 iframe은 parent runtime을 직접 호출하지 않고 `postMessage` 기반 `welib` RPC만 사용해야 한다.
* 외부 fetch, websocket, 로컬 저장, 세션/actor id 조회, 편의 기능 요청은 parent 플랫폼 런타임이 브로커 역할을 맡는다. 게임 런타임의 직접 브라우저 API 사용은 PoC 정책상 금지하고, 기술적으로는 shell CSP와 sandbox를 통해 최대한 차단한다.
* `games/<slug>/main.c`에서 플랫폼 전용 `__EMSCRIPTEN__` 코드를 제거하고, 플랫폼 소유 엔트리포인트가 웹 실행 정책을 담당하게 만들 수 있다.

## 웹 전용 개발 흐름에 대한 현재 판단

이번 실험에서는 게임 개발자의 우선 실행 환경을 웹 플랫폼으로 둔다.

따라서 개발자용 빌드에서 네이티브 fallback을 굳이 유지할 필요는 없다.

현재 더 적합한 방향은 아래와 같다.

* 게임 개발자는 `main()`을 직접 작성하지 않는다.
* 게임 개발자는 `game_config()`, `game_init()`, `game_update_draw()` 같은 게임 로직 함수만 작성한다.
* 플랫폼 소유 엔트리포인트가 `emscripten` 의존, 메인 루프, 세션 동기화 같은 웹 전용 정책을 담당한다.
* 게임 개발자 관점에서 플랫폼과의 계약은 `welib.h` 하나에 모여 있어야 한다.

이 구조에서는 `__EMSCRIPTEN__`가 게임 개발자 코드에서 사라진다.

이 방향이 현재 목표와 가장 잘 맞는다.

## 디렉토리 및 소유권 원칙

현재 구조에는 다음이 존재한다.

* `vendor/raylib`
* `game_platform/build_game.sh`
* `game_platform/include/welib.h`
* `game_platform/src/platform_main.c`
* `game_platform/src/welib.c`
* `games/game1/main.c`
* `games/game1/manifest.toml`

소유권 원칙은 아래와 같다.

* 게임 개발자는 각 `games/<slug>/main.c`, `games/<slug>/manifest.toml`만 수정 가능하다고 가정한다.
* `vendor/raylib`, `game_platform/build_game.sh`, `game_platform/include/welib.h`, `game_platform/src/platform_main.c`, `game_platform/src/welib.c`는 플랫폼이 소유한다.

이 원칙은 이후 여러 게임 디렉토리를 추가하더라도 유지되어야 한다.

## 기술 제약 및 운영 원칙

* `vendor/raylib` 디렉토리는 외부 소스다.
* 준비 방식은 `git clone https://github.com/raysan5/raylib.git` 후 `make PLATFORM=PLATFORM_WEB -B` 결과물 사용이다.
* 따라서 `vendor/raylib` 디렉토리는 Git 관리 대상에서 제외되어야 한다.

개발 프로세스 관련 원칙:

* Git을 적극적으로 사용한다.
* 필요하면 브랜치를 분리한다.
* 커밋 메시지는 상세하게 작성한다.
* 이번 실험의 중추 문서는 `AGENTS.md` 하나로 유지한다.
* 별도 지침 문서나 설계 문서는 정말 필요한 경우에만 만든다.
* 새 결정사항, 제약, 실험 결과는 우선 `AGENTS.md`에 반영한다.

## 보안 기준

이번 PoC의 보안 모델은 아직 완성형 sandbox가 아니라, 브라우저 iframe 격리와 플랫폼 소유 `welib` RPC를 조합해 위험한 기능을 parent 런타임으로 집중시키는 단계다.

현재 보안 방향:

* 게임 iframe은 `allow-same-origin` 없이 `allow-scripts`만 사용한다.
* 실제 별도 origin 분리가 아직 없으므로, 이번 단계에서는 path 구분을 가상 origin 경계로 가정한다.
* 게임 iframe 내부에서는 direct parent runtime 호출을 허용하지 않는다.
* `welib` 브라우저 행위는 `postMessage` RPC로 parent 플랫폼 런타임에 요청한다.
* parent 런타임은 외부 fetch, websocket, IndexedDB 저장, actor id 공개, 편의 기능 요청을 브로커링한다.
* game shell은 `Module.welibRequest` 같은 공개 RPC 함수를 제공하지 않는다.
* game shell은 per-load capability token을 생성하고, `welib.c` glue 내부 RPC에만 붙인다.
* parent 런타임은 capability token이 없거나 일치하지 않는 RPC를 거부한다.
* capability token은 raw forged `postMessage`를 줄이는 방어일 뿐, 같은 JS realm 안의 악성 코드와 `welib` glue를 완벽히 구분하는 보안 경계는 아니다.
* parent 런타임은 token이 맞더라도 manifest, 사용자 동의, origin allowlist, 저장소 scope, 인자 범위를 다시 검증해야 한다.
* game shell CSP는 직접 네트워크 연결을 막기 위해 `connect-src 'none'`를 사용한다.
* 게임 산출물은 sandbox에서 별도 wasm fetch가 필요 없도록 single-file HTML로 빌드한다.
* 게임 개발자 소스는 Emscripten 링크 입력에 직접 넣지 않는다. `build_game.sh`는 `games/<slug>/main.c`를 먼저 제한된 wasm object로 컴파일하고, 그 object만 플랫폼 소유 `platform_main.c`, `welib.c`, raylib와 함께 Emscripten 링크 단계에 넣는다.
* 게임 개발자 소스에서는 Emscripten JS 삽입 표면과 직접 브라우저 API 사용을 금지한다. 현재 빌드는 `games/<slug>/main.c`를 먼저 wasm object로 컴파일한 뒤, object에 남은 `em_js`, `em_asm`, `__em_js`, `emscripten_asm_const`, `emscripten_run_script`, `__asyncjs__` 같은 Emscripten JS 삽입 흔적을 발견하면 실패한다.
* 게임 object의 undefined import는 allowlist 방식으로 검사한다. 허용되는 import는 플랫폼이 제공하는 raylib archive의 defined symbol, `welib.h`에 선언된 `welib_*` 함수, 제한된 libc helper, wasm relocation에 필요한 내부 symbol로 한정한다.
* `game4`의 `__welibRpc` 무력화 예시는 capability token의 한계를 보여주는 negative fixture다. 현재 보안 방향에서는 이런 코드는 런타임에서 방어하기보다 빌드 입력 단계에서 차단되어야 한다.

### 게임 코드 빌드 경계

게임 개발자 코드와 플랫폼 소유 웹 런타임 사이에는 빌드 경계를 둔다.

현재 `build_game.sh`의 단계는 아래와 같다.

1. 게임 소스만 `clang --target=wasm32-unknown-unknown`로 object 파일까지 컴파일한다.
2. 생성된 object의 섹션, 심볼, import name에서 Emscripten JS 삽입 흔적을 검사한다.
3. 생성된 object의 undefined import가 플랫폼 allowlist 안에 있는지 검사한다.
4. 검사를 통과한 게임 object를 플랫폼 소유 `platform_main.c`, `welib.c`, raylib와 함께 `emcc`로 링크한다.

이 구조의 목적은 게임 코드가 Emscripten의 JS glue 생성 기능에 직접 참여하지 못하게 하는 것이다.

따라서 게임 개발자는 `raylib.h`와 `welib.h` 기반의 C API만 사용해야 하며, 브라우저 기능은 직접 호출하지 않고 `welib`를 통해 parent 플랫폼 런타임에 요청해야 한다.

현재 검사는 완전한 C 파서 기반 sandbox가 아니라 object 검사, import allowlist, 컴파일 경계를 조합한 PoC 단계의 제한이다. 소스 주석이나 문자열 때문에 실패하지 않도록 소스 토큰 검사는 사용하지 않는다. 이후 실제 보안 경계로 발전시키려면 전처리 후 AST 검사, 빌드 sandbox, 허용 헤더 목록, 최종 wasm/HTML 출력물 검사를 추가해야 한다.

### 허위 RPC 차단의 의미와 한계

현재 capability token 조치는 `game4`가 시도한 것처럼 임의 JS가 직접 `window.parent.postMessage({ type: "poc1-welib-request", ... })`를 만들어 보내는 단순 forged RPC를 차단한다.

차단이 가능한 이유:

* shell은 iframe 로드마다 난수 기반 capability token을 생성한다.
* shell은 capability token을 `Module` 같은 공개 객체에 올리지 않는다.
* shell은 공개 `Module.welibRequest` 함수를 제공하지 않는다.
* `welib.c`의 Emscripten JS glue만 shell 내부 함수 `__welibRpc()`를 호출하며, 이 함수가 capability token을 RPC payload에 붙인다.
* parent runtime은 최초 `poc1-welib-ready`에서 받은 capability와 이후 RPC의 capability를 비교한다.
* capability가 없거나 다르면 parent runtime은 해당 RPC를 `invalid-welib-capability`로 거부한다.

이 조치가 보호하는 범위:

* game4처럼 token 없이 직접 만든 `poc1-welib-request` 메시지
* parent runtime global을 직접 호출하려는 이전 방식의 우회
* 공개 `Module.welibRequest`를 호출하거나 monkey patch하려는 단순 공격
* iframe 밖의 다른 frame/window에서 game iframe을 가장해 보내는 단순 메시지

이 조치가 보호하지 못하는 범위:

* 같은 JS realm 안에서 실행되는 악성 코드가 shell closure 내부 함수나 token에 접근할 수 있는 취약점이 생기는 경우
* 게임 소스가 `EM_JS`, `EM_ASM`, `emscripten_run_script` 같은 경로로 임의 JS를 넣고, Emscripten glue와 같은 권한에서 실행되는 경우
* `welib`의 정상 C API를 악의적으로 호출해 사용자를 속이는 사유 문구를 표시하거나 반복적으로 권한 요청을 유도하는 경우
* parent runtime의 method별 정책 검증이 누락된 경우
* 실제 origin 분리가 없어 브라우저 정책만으로 플랫폼과 게임의 완전한 출처 분리가 보장되지 않는 문제

따라서 capability token은 “RPC 메시지가 적어도 현재 shell의 내부 RPC 경로를 거쳤는가”를 검사하는 완화책이다. 이것만으로 악성 게임 코드와 정상 `welib` 호출을 완벽히 구분할 수는 없다. 실질적인 보안 경계는 iframe sandbox, CSP, parent-side 정책 재검증, 빌드 입력 제한, 실제 origin 분리를 함께 적용해야 성립한다.

향후 실제 보안 경계로 발전시키려면 다음이 필요하다.

* 게임을 플랫폼과 실제 별도 origin에서 서빙한다.
* 현재의 object 검사보다 강한 빌드 입력 검증을 도입한다. 예를 들어 전처리 후 AST 검사로 허용 헤더와 허용 함수 호출만 통과시키고, 최종 wasm/HTML 출력물에 금지 심볼이나 JS glue 섹션이 없는지 검사한다.
* 빌드 sandbox로 컴파일 단계의 파일 접근, 네트워크, CPU, 메모리, 시간, 출력 크기를 제한한다.
* 정적 자산은 manifest 기반 allowlist, MIME/크기/개수 제한, hash 기반 immutable path로 관리한다.
* `weproto` 같은 공통 계약으로 RPC method, payload, response, error code를 명시적으로 타입화한다.

## 구조 결정

이번 PoC에서는 Rust 서버 구성요소만 하나의 workspace 안에서 관리한다.

선택 이유는 다음과 같다.

* 서버와 공통 계약 타입을 하나의 공통 crate로 고정하기 쉽다.
* 버전 드리프트 없이 `platform`, 공통 타입을 함께 진화시킬 수 있다.
* PoC 단계에서 릴리즈/배포 체계를 불필요하게 복잡하게 만들지 않아도 된다.

다만 workspace를 선택하더라도 의존 경계는 엄격하게 둔다.

* `platform`은 네이티브 타겟 전용 crate다.
* `weproto`는 타겟 중립 crate다.
* `welib`는 Rust crate가 아니라 C 라이브러리로 관리한다.

초기 권장 구조:

* `platform`: Actix 기반 서버와 HTML 렌더링
* `weproto`: 요청, 응답, 권한, 런타임 이벤트 등 공유 계약
* `welib.c`: 브라우저 요청 API와 플랫폼 브리지
* `platform_main.c`: 웹 엔트리포인트와 실행 루프

`weproto`에는 아래 성격의 코드만 넣는다.

* 직렬화 가능한 데이터 구조
* 에러 코드
* 권한/동의 상태 표현
* 플랫폼과 런타임 사이 메시지 규약

반대로 아래 코드는 공통 crate에 넣지 않는다.

* Actix, Askama, 브라우저 API, wasm 바인딩
* 파일시스템, 네트워크, 스레드 등 타겟 의존 구현
* 게임별 로직

## 현재 열린 질문

아직 결정되지 않았지만, 이후 설계에서 반드시 답해야 하는 질문들이다.

* 외부 데이터 반출 동의 흐름을 런타임에서 어떤 API 형태로 노출할 것인가

## 당장 판단 기준

이후 구현 제안이나 코드 변경은 아래 기준으로 평가한다.

* 게임 개발자가 수정해야 하는 표면적이 줄어드는가
* 신뢰하지 않는 게임 코드의 권한이 축소되는가
* 여러 게임으로 확장하기 쉬워지는가
* Rust 서버와 브라우저 런타임 사이의 계약이 더 명확해지는가
* PoC 단계에서 과도한 복잡도를 도입하지 않는가
