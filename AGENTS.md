# AGENTS.md

## Tool economy and cost control

- Before choosing a tool or external service, assess whether it consumes a finite quota, metered credits, paid compute, or other billable resources. Prefer methods that avoid recurring or finite usage costs when they can achieve the same result reliably.
- Prefer existing local capabilities, cached artifacts, built-in integrations, direct APIs, and free/public resources where appropriate. Use metered browser automation or paid external services only when the required interaction or capability is genuinely unavailable through lower-cost methods.
- Do not use a costly or quota-limited capability for routine work when an equivalent lower-cost method is available. Batch related read operations, avoid redundant polling and searches, reuse verified results, and keep test matrices and validation runs proportionate to the question being answered.
- Do not incur charges, purchase credits, enable paid services, start paid compute, or change billing plans without the repository owner's explicit approval. If a required operation has a material or uncertain cost, stop and explain the cost/benefit before proceeding.
- Never trade away correctness, security, provenance, or required validation merely to save cost. Record when a lower-cost check is only partial, synthetic, or otherwise weaker than the required qualification.

## CI

- Use CI for lightweight tasks and tests: the format, build, CTest, clang-tidy and compatibility-doc checks in `.github/workflows/ci.yml`. Run heavy work locally: long builds, GPU suites, benchmarks and title runs.
- Verify the exact head and read failed job logs. A queued, skipped or unstarted job is not a pass.
