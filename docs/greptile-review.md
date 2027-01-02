# Review one FactoryTower change

Follow [D-026](../AGENTS.md#local-review-and-approval-on-main-d-026). Greptile receives the review diff and saves the review to the account. Use the existing FactoryTower connection and [project instructions](greptile-instructions.txt). Leave account, organization and global settings alone.

## Separate the change from pending work

1. Before editing, capture the local starting state in a private ignored directory under `build/`. Save HEAD, status, separate staged and unstaged binary-capable patches, and the names **and contents** of non-ignored untracked files. Keep copies of files you expect to edit. Keep this snapshot local. Leave the live index and worktree intact.
2. After required tests and QA, compare the result with that snapshot. Include every changed technical hunk, test and new text file in scope. Exclude unchanged prior work, secrets, generated QA output and binaries. Review visuals under D-022. Never override Greptile’s sensitive-file filter.
3. Use the published full SHA of `main` as the review base. Check that local `main`, HEAD and `origin/main` match `git ls-remote origin refs/heads/main`. Stop on a mismatch. Never push pending work to create a base.
4. Prepare a Git text patch against that base. For clean paths use `git diff "$base" -- <paths>`. For a new file use `git diff --no-index -- /dev/null <path>` from the root (exit 1 means different). For overlapping edits, start with the published file in a scratch copy, replay only the iteration’s edits and diff that copy against the published version with repository-relative paths. Check the result against the starting snapshot. If the change depends on excluded work, report the gap before sending anything.

## Inspect before sending

From the project root, set `base` to the verified SHA and `patch` to the private patch path. Use one dedicated Bash session for preparation, inspection and submission.

```bash
set -eu
umask 077
root=$(pwd -P)
review=$(bash scripts/prepare_review.sh "$base" "$patch")
[[ ${review%/*} == "$root/build" && ${review##*/} =~ ^review\.[[:alnum:]]{8}$ ]]
readonly review
trap 'rm -rf -- "$review"' EXIT
head=$(git -C "$review" rev-parse HEAD)
git -C "$review" diff --check "$base" HEAD
git -C "$review" diff "$base" HEAD
```

The helper returns a private repository under `build/` with one deterministic commit per patch on its own `main`. Inspect the **entire** diff, including context and new files, for omissions, unrelated work and sensitive data. Run focused offline checks in this copy where practical. If checks leave changes or extra files, recreate the copy and verify it again. Never push from it or open a PR.

## Run once and verify

Allow one initial review and at most one paid recheck for material fixes per change. In the same session, reserve a private receipt for the exact base and head. Keep it even if the command fails or returns partial output.

```bash
state=$(git -C "$review" status --porcelain --untracked-files=all --ignored)
[[ -z $state && $(git -C "$review" rev-parse HEAD) == "$head" ]]
prompt=$(git -C "$review" show "$head:docs/greptile-instructions.txt")
[[ $prompt =~ [^[:space:]] ]]
receipts="$root/build/greptile-receipts"
mkdir -p -- "$receipts"
[[ ! -L $receipts && -O $receipts && $(stat -c %a "$receipts") == 700 ]]
receipt="$receipts/$base.$head"
if ! mkdir -- "$receipt"; then
  echo "No submission. Check $receipt and recover the original review." >&2
  exit 1
fi
printf '%s\n' "$prompt" > "$receipt/prompt.txt"
(cd "$review" && greptile review --tier BASE --target-branch "$base" \
  --instructions "$prompt" --json) > "$receipt/result.json"
```

Verify the repository, base, head, `status` (`COMPLETED`) and `tier` (`BASE`). Completed FactoryTower BASE trials reported 0.2 credits each. Future costs may vary. Report actual `billableCredits` or say when unavailable. Use no other tier or add-on without user direction.

If interrupted, recover the existing review by ID with `greptile review get "$id" --json`. If the ID is missing, use `greptile review list --remote-url "$(git remote get-url origin)" --json` and match the exact base and head. Check subsequent pages if needed. Avoid duplicate charges. Report unresolved or failed runs. Exit the session to remove the disposable repository.

## Verify fixes

Reconcile the result with all pages of `greptile findings list --review-id "$id" --json`. A reused finding ID can retain its original `reviewId`. Record both the current and original review IDs, finding ID, evidence, disposition and relevant tests privately. The main agent verifies the evidence and delegates fixes and retesting.

For material changes, repeat inspection and review with the **same base** and original patch followed by each scoped fix patch in order. Use `bash scripts/prepare_review.sh "$base" "$patch" "$fix_patch"` in the preparation step. Verify the previous head remains in the history. Check every earlier finding against the new code and tests. A missing finding or a changed ID cannot establish that a defect is fixed. Clean up scratch copies and patches when finished. Approval, commit and push happen only in the real checkout under D-026.
