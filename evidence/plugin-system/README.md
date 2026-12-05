# Plugin system evidence

- Packaging and offline Scala installation include the final artifact sizes, SHA-256 manifest and read-only CentOS replay. [Packaging evidence](packaging-README.md)
- SDK, host, Scala and process-cleanup evidence includes the implementation checks and reproduction commands. [SDK](sdk/README.md) · [Host](host/README.md) · [Native host](native-host/README.md) · [Scala](scala/README.md) · [Process cleanup](process-group/README.md)
- The independent verifier recorded early controls and the final packaged application checks. [Preflight](review-preflight/README.md) · [Final verification](review-final/)

## Normalization for sharing

`$WORKTREE` represents the original checkout root in the Scala and SDK logs. The preflight Scala launch log uses a placeholder for the upstream syntax-definition author and contact. The log still records that the bare build resolved the upstream definition. The substitutions preserve the recorded commands, relative paths, checksums, and test outcomes.

Text evidence was screened for local account labels and home paths, terminal prompts, email addresses, credential patterns, and environment dumps. The `HOME` and XDG assignments shown in replay commands refer to isolated test fixtures. Screenshots were screened with OCR for visible account labels, terminal prompts, paths and credential patterns.
