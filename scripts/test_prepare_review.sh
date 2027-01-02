#!/usr/bin/env bash
# No network or credentials. All Git operations run in a disposable repository.
set -euo pipefail
unset CDPATH
cd "$(dirname "$0")/.."
mkdir -p build
tmp=$(mktemp -d "$PWD/build/test-review.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
for name in "${!GIT_@}"; do unset "$name"; done
export GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1 GIT_ALLOW_PROTOCOL=''
export GIT_AUTHOR_NAME=Tester GIT_AUTHOR_EMAIL=test@example.invalid
export GIT_COMMITTER_NAME=Tester GIT_COMMITTER_EMAIL=test@example.invalid
origin=https://github.com/FBakkensen/FactoryTower.git
mkdir -p "$tmp/repo"/{scripts,build}
cp scripts/prepare_review.sh "$tmp/repo/scripts/"
cd "$tmp/repo"
git init -q -b main
git remote add origin "$origin"
echo build/ > .gitignore
echo base > shared
mkdir docs
echo reviewed > docs/greptile-instructions.txt
echo obsolete > removed
git add .
git commit -qm base
base=$(git rev-parse HEAD)
git update-ref refs/remotes/origin/main "$base"

# Construct two consecutive diffs, then put unrelated work in the same file.
echo first > shared
echo new > added
git add shared added
git rm -q removed
git diff --cached --binary > build/first.patch
first_tree=$(git write-tree)
echo second > shared
git diff --binary > build/second.patch
git add shared
second_tree=$(git write-tree)
git restore --source=HEAD --staged --worktree shared added removed
printf '\0binary' > shared
git diff --binary -- shared > build/binary.patch
ln -s shared link
git diff --no-index -- /dev/null link > build/link.patch || [[ $? == 1 ]]
unlink link
echo live > docs/greptile-instructions.txt
echo staged > shared
git add shared
echo unstaged > shared
echo private > pending
touch build/empty.patch

snapshot() {
    git show-ref
    git symbolic-ref HEAD
    git remote -v
    git worktree list --porcelain
    git --no-optional-locks status --porcelain -uall
    sha256sum .git/index shared removed pending docs/greptile-instructions.txt
    find build -mindepth 1 | sort
}
snapshot > "$tmp/before"
prepare() { bash scripts/prepare_review.sh "$base" "$@"; }
check_result() {
    local dir=$1
    local expected=$2
    [[ -d "$dir/.git" && "$dir" == "$PWD/build/"* && "$dir" == "$(realpath "$dir")" ]]
    [[ $(git -C "$dir" branch --show-current) == main ]]
    [[ $(stat -c %a "$dir") == 700 && $(git -C "$dir" rev-parse HEAD^{tree}) == "$expected" ]]
    [[ $(git -C "$dir" remote get-url origin) == "$origin" ]]
    [[ -z $(git -C "$dir" status --porcelain) && ! -e "$dir/pending" ]]
    [[ $(cat "$dir/added") == new && ! -e "$dir/removed" ]]
    [[ $(cat "$dir/docs/greptile-instructions.txt") == reviewed ]]
}
first=$(prepare build/first.patch)
check_result "$first" "$first_tree"
[[ $(cat "$first/shared") == first && $(git -C "$first" rev-parse HEAD^) == "$base" ]]
id=$(git -C "$first" rev-parse HEAD)
# A wall-clock commit timestamp must not change the first review's identity.
sleep 1
second=$(prepare build/first.patch build/second.patch)
check_result "$second" "$second_tree"
[[ $(cat "$second/shared") == second && $(git -C "$second" rev-parse HEAD^) == "$id" ]]
again=$(prepare build/first.patch build/second.patch)
check_result "$again" "$second_tree"
[[ $(git -C "$again" rev-parse HEAD) == "$(git -C "$second" rev-parse HEAD)" ]]
rm -rf -- "$first" "$second" "$again"
diff -u "$tmp/before" <(snapshot)

reject() {
    snapshot > "$tmp/state"
    if prepare "$@" > "$tmp/out" 2> "$tmp/error"; then
        echo "Unexpected success for $*" >&2
        exit 1
    fi
    [[ ! -s "$tmp/out" && -s "$tmp/error" ]]
    diff -u "$tmp/state" <(snapshot)
}
base=$(git commit-tree HEAD^{tree} -m other) reject build/first.patch
reject build/empty.patch
reject build/binary.patch
reject build/link.patch
reject build/first.patch build/first.patch
git switch -qc other
reject build/first.patch
git switch -q main
git remote set-url origin git@github.com:FBakkensen/FactoryTower.git
reject build/first.patch
git remote set-url origin "$origin"
git update-ref refs/remotes/origin/main "$(git commit-tree HEAD^{tree} -m other)"
reject build/first.patch
echo 'Review preparation checks passed.'
