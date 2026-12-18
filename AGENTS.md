# TAW Racing — AI 개발 지침
이 저장소는 LibreCorsa의 검증된 MIT 코드 시점을 참고하여 **독자적인 UE5 차량 동역학 및 레이싱 샌드박스**를 개발한다. 게임 UI, 차량·서킷·음악·그래픽은 독창적으로 제작한다. 이 문서는 ue5-mit-dev 계열 작업에 적용한다.

## 작업 전 필독
1. docs/PROGRESS.md의 현재 작업 ID, 마지막 검증, 다음 작업을 확인한다.
2. docs/ARCHITECTURE.md와 docs/LICENSE_AUDIT.md를 읽고 해당 작업의 범위만 연다.
3. docs/ROADMAP.md에서 한 개의 작업을 선택하고 필요시 docs/DECISIONS.md의 관련 ADR만 확인한다.
4. 브랜치/HEAD를 확인한다. 기준은 70b4bf7fb42e410c91782687f49af1bb3ae0161b, 개발 브랜치는 ue5-mit-dev. main은 AGPL 이후의 원본 보존용이다. main에 커밋/병합/강제 푸시/삭제 금지. AGPL 이후 코드를 병합하거나 복사하지 않는다.

## 개발 원칙
- 먼저 독립 C++ 수치 코어와 테스트를 만들고, UE 어댑터를 나중에 작성한다. 레퍼런스 TypeScript와 수치 비교 없이 고치거나 튜닝하지 않는다.
- SI 단위(m, kg, s, N, rad); 좌표, 부호, 통합 스텝, 초기 조건을 명시한다. 회전·좌표 변환과 접지 손실은 별도 테스트한다.
- 원본 LICENSE/CREDITS 보존; 새 코드·파라미터·에셋 출처를 기록한다. 미승인 외부 데이터/에셋은 포팅·패키징 금지.
- 기존 TS 코드 및 자산은 참조용으로 보존하고 새 native/ 영역을 사용한다. Unreal 엔진 코드, 비밀키, 빌드 결과, 거대 에셋을 커밋하지 않는다.
- 원본 사이트 배포/호스팅/텔레메트리/외부 AI 리뷰를 호출하거나 활성화하지 않는다. 기존 .github/workflows를 검토한 후 코드 변경 push 전에 별도의 안전한 CI 계획을 세운다. 승인 없이 유료 서비스나 대규모 클라우드 실행 금지.

## 비용 절약 / 모델 인계
- 기본은 경량 모델·좁은 변경 범위. 고급 모델은 설계 난제, 반복 실패, 수치 불안정 및 보안/라이선스 검토에 한정. 모델 자동 전환/사용량 보장은 하지 않는다.
- 먼저 파일 목록, rg, git diff, 관련 함수만 사용. 전체 리포지토리/로그를 매번 다시 읽지 말 것. 반복 계산은 스크립트로 수행.
- 각 작업은 한 기능·한 검증 묶음에 한정. 실패 시 원인과 재현법 기록; 동일 실패 횟수만으로 중단하지 않는다. 가설 수립, 수정, 재검증을 반복하고 막히면 독립 작업 후 재검토한다. 허용오차 완화 및 검증 우회 금지. 광범위 테스트는 마일스톤에서만. 비용/시간이 큰 실행 전 승인.
- 끝날 때 PROGRESS.md에 날짜, 작업 ID, 변경 파일, 실행한 명령/결과, 미실행 테스트, 다음 한 작업, 차단 요인을 기록하고 결정을 바꾸었으면 DECISIONS.md도 갱신한다. 확인되지 않은 테스트를 PASS라 하지 않는다.
- 사용자가 잠든 동안에도 승인된 작업 범위 안에서 안전한 문서/코드 변경만 진행; 새로운 비용, 외부 공개, 위험한 변경은 별도 승인.

## Playable Alpha
- Keep the shipping candidate local. See docs/ALPHA.md for controls. Exercise refined parity, handling, alpha and endurance in both configurations before testing UE.
- Use separate folders for builds. Record raw frame measurements before rerunning the benchmark. A rendered run and NullRHI have different coverage. Never infer physical controller or speaker behaviour from either.
