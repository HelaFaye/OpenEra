# AGENTS.md

## Tool economy and cost control

- Before choosing a tool, assess whether it consumes a finite quota, metered credits, paid compute, or other billable resources. Prefer methods that avoid recurring or finite usage costs when they can achieve the same result reliably.
- Prefer, in order where appropriate: inspect the existing worktree and cached artifacts; use local commands and tests; use already-available GitHub/API or connected-app tools; use free/public documentation and CI allowances; use metered browser automation or paid external services only when interaction or capability is genuinely unavailable through lower-cost methods.
- Use TinyFish/browser automation only for tasks that genuinely require a live interactive browser. Do not use it for routine repository reads, diffs, file edits, GitHub metadata, or other operations supported by direct GitHub/API tools.
- Batch related read operations, avoid redundant polling/searching, reuse verified results, and keep test matrices and CI jobs proportionate to the question being answered. Prefer focused deterministic checks before expensive or broad runs.
- Do not incur charges, purchase credits, enable paid services, start paid compute, or change billing/runner plans without the repository owner's explicit approval. If a required operation has a material or uncertain cost, stop and explain the cost/benefit before proceeding.
- Never trade away correctness, security, provenance, or required validation merely to save cost. Record when a lower-cost check is only partial, synthetic, or otherwise weaker than the required qualification.
