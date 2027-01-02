#!/usr/bin/env bash
# Only prepare the selected patches. The caller inspects the full diff, submits
# separately, and removes the returned private directory after use.
set -euo pipefail
umask 077
fail() { printf '%s\n' "$*" >&2; exit 1; }
(( $# >= 2 )) || fail "Usage: $0 FULL_BASE_SHA PATCH [FOLLOW_UP_PATCH ...]"
base=$1
shift
[[ $base =~ ^[0-9a-f]{40}$ ]] || fail "Expected a full base commit SHA"

# A caller's index, work tree, object store or config must never redirect writes.
unset CDPATH
for variable in "${!GIT_@}"; do unset "$variable"; done
export GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null GIT_ALLOW_PROTOCOL=file
export GIT_NO_REPLACE_OBJECTS=1 GIT_NO_LAZY_FETCH=1
root=$(cd -P -- "$(dirname -- "$0")/.." && pwd -P)
source_git() { git -C "$root" "$@"; }
[[ $(source_git rev-parse --show-toplevel) == "$root" &&
   $(source_git symbolic-ref HEAD) == refs/heads/main &&
   $(source_git rev-parse HEAD) == "$base" &&
   $(source_git rev-parse refs/remotes/origin/main) == "$base" ]] ||
    fail "Expected approved base on main and origin/main"
origin=$(source_git remote get-url --all origin)
[[ $origin == https://github.com/FBakkensen/FactoryTower.git &&
   $(source_git remote get-url --push --all origin) == "$origin" ]] ||
    fail "Expected the FactoryTower origin without embedded credentials"
[[ ! -L "$root/build" ]] && source_git check-ignore -q build/ ||
    fail "Expected an ignored build directory inside FactoryTower"
mkdir -p -- "$root/build"
review=$(mktemp -d "$root/build/review.XXXXXXXX")
trap 'rm -rf -- "$review"' EXIT
trap 'exit 1' HUP INT TERM
review_git() { git -C "$review" "$@"; }

# Copy just the approved snapshot. No shared objects, worktrees, tags or network.
git init -q --template= --initial-branch=main "$review"
review_git fetch -q --depth=1 --no-tags --no-recurse-submodules "$root" "$base"
review_git remote add origin "$origin"
review_git read-tree -u --reset "$base"
export GIT_AUTHOR_NAME=Evaluation GIT_AUTHOR_EMAIL=evaluation@example.invalid
export GIT_COMMITTER_NAME=$GIT_AUTHOR_NAME GIT_COMMITTER_EMAIL=$GIT_AUTHOR_EMAIL
parent=$base
for patch in "$@"; do
    [[ -f $patch && -s $patch ]] || fail "Expected a nonempty patch file"
    review_git apply --index < "$patch"
    modes=$(review_git diff --cached --no-renames --raw "$parent")
    [[ ! $modes =~ :([0-9]{6}[[:space:]])?(120000|160000)[[:space:]] ]] ||
        fail "Symlinks and submodules are unsupported"
    review_git diff --cached --check "$parent" >&2
    changes=$(review_git diff --cached --no-renames --numstat "$parent")
    [[ -n $changes ]] || fail "Empty patch"
    while IFS=$'\t' read -r added removed path; do
        [[ $added != - && $removed != - && $path != \"* ]] || fail "Expected ordinary text paths"
        case /${path,,}/ in
            */.git/*|*/.gitmodules/*|*/.gitattributes/*|*/.env*/*|*/.ssh/*|*/.aws/*|*/.npmrc/*|*/.netrc/*|*/id_rsa/|*/id_ed25519/|*.pem/|*.key/|*.p12/|*.pfx/)
                fail "Refusing sensitive or Git control files" ;;
        esac
        if review_git check-ignore -q --no-index -- "$path"; then
            fail "Ignored path in patch"
        elif [[ $? != 1 ]]; then
            fail "Could not check patch path"
        fi
    done <<< "$changes"
    # A repeated patch chain must have the same head, including on a later day.
    timestamp=$(( $(review_git show -s --format=%ct "$parent") + 1 ))
    export GIT_AUTHOR_DATE="@$timestamp +0000" GIT_COMMITTER_DATE="@$timestamp +0000"
    parent=$(review_git commit-tree "$(review_git write-tree)" -p "$parent" -m 'Review selected changes')
done
review_git update-ref refs/heads/main "$parent"
[[ $(review_git rev-parse HEAD^{tree}) != "$(review_git rev-parse "$base^{tree}")" ]] ||
    fail "No net changes"
pending=$(review_git status --porcelain)
[[ -z $pending ]] || fail "Unexpected pending changes in review copy"
review_git diff --stat "$base" HEAD >&2
review_git log -1 --format='Review head %h' >&2
printf '%s\n' "$review"
trap - EXIT
