# Settings flush lifetime

Tested against `origin/dev` base `43e34e3` in the pinned Qt6 image `sha256:675ee2a62f2518aae8a61905e4c28c40dc1f780e75afb007082dca4bc6f9daf5`.

`SettingsClient::flush` processes Qt events, so a settings completion can close the owning widget and destroy the client before event processing returns. The earlier independent sanitizer check observed a read of the destroyed client when `flush` resumed. `flush` now checks the client lifetime after both event pumps. It returns `false` on destruction and retains the existing result for a live client, including when no jobs are pending or a timeout leaves work queued. Preferences Apply, OK, language persistence, and the Environment page check their lifetimes after reentrant calls. The language save callback owns its result across a timeout.

```bash
source scripts/lib-qt.sh
run_in_qt6_container cmake --build target/qt6-build --parallel 5 \
  --target vedit-workspace-settings-selftest vedit-app
run_in_qt6_container ctest --test-dir target/qt6-build -V \
  -R '^vedit-workspace-settings-selftest$' --no-tests=error
run_in_qt6_container ctest --test-dir target/qt6-build \
  -R '^vedit-workspace-settings-selftest$' --repeat until-fail:5 \
  --output-on-failure --no-tests=error
run_in_qt6_container ctest --test-dir target/qt6-build \
  -R '^(vedit-ui-scale-restart|vedit-env-import-ui)$' \
  --output-on-failure --no-tests=error
```

The settings selftest reported `SETTINGS-SELFTEST ok=1 checks=577 failures=0` and passed five consecutive reruns. Its ten new checks cover idle flush, timeout and eventual drain, owner destruction during a completion or the final event pump, suppression of later callbacks, and destruction during Preferences Apply, OK, language persistence, or Environment flush. Both adjacent tests passed. The existing formatter-restart and ordered settings checks remain in the suite.
