# Plugin system evidence

These 2026-12-05 records describe the earlier native-plugin candidate. Its dedicated provider receipts are available in checkout `48886083d1432654fa88f04d91e72cb365c5f8a2`.

- Packaging checks recorded the earlier candidate’s sizes, SHA-256 manifest and read-only CentOS replay. [Packaging evidence](packaging-README.md)
- SDK, host and process-cleanup evidence records the implementation checks. [SDK](sdk/README.md) · [Host](host/README.md) · [Native host](native-host/README.md) · [Process cleanup](process-group/README.md)
- The independent verifier recorded early controls and the final packaged application checks. [Preflight](review-preflight/README.md) · [Final verification](review-final/)

## Normalization for sharing

`$WORKTREE` represents the original checkout root in the Scala and SDK logs. The preflight Scala launch log uses a placeholder for the upstream syntax-definition author and contact. The log still records that the bare build resolved the upstream definition. The substitutions preserve the recorded commands, relative paths, checksums, and test outcomes.

Text evidence was screened for local account labels and home paths, terminal prompts, email addresses, credential patterns, and environment dumps. The `HOME` and XDG assignments shown in replay commands refer to isolated test fixtures. Screenshots were screened with OCR for visible account labels, terminal prompts, paths and credential patterns.
