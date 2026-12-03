#!/bin/sh
# Regression tests for .githooks/pre-commit.
#
# Each case runs the hook in a throwaway repository with a fake clang-format
# that collapses runs of spaces, so the tests need no real clang-format and
# can make it fail on purpose. Run with: make -C src/robot test-hooks
# (or directly: sh src/computer/tests/test_pre_commit_hook.sh)
set -eu

here=$(cd "$(dirname "$0")" && pwd)
top=$(git -C "$here" rev-parse --show-toplevel)
hook="$top/.githooks/pre-commit"
want=$(cat "$top/.clang-format-version")

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# Fake clang-format. FAKE_CF_VERSION overrides the reported version,
# FAKE_CF_FAIL=1 fails every formatting call, FAKE_CF_FAIL_INPLACE=1 fails
# only the in-place (-i) call on the working copy.
fake="$work/clang-format"
cat >"$fake" <<'EOF'
#!/bin/sh
for a; do
    [ "$a" = --version ] && { echo "clang-format version $FAKE_CF_VERSION"; exit 0; }
done
[ "${FAKE_CF_FAIL:-0}" = 1 ] && { echo "fake clang-format: failure" >&2; exit 1; }
inplace=0 last=
for a; do
    [ "$a" = -i ] && inplace=1
    last=$a
done
if [ "$inplace" = 1 ]; then
    [ "${FAKE_CF_FAIL_INPLACE:-0}" = 1 ] && { echo "fake clang-format: -i failure" >&2; exit 1; }
    tr -s ' ' <"$last" >"$last.fmt" && mv "$last.fmt" "$last"
else
    tr -s ' '
fi
EOF
chmod +x "$fake"

failures=0
pass() { echo "ok   - $1"; }
fail() {
    echo "FAIL - $1" >&2
    failures=$((failures + 1))
}

# new_repo NAME: create a repository with one staged, unformatted file a.c.
new_repo() {
    repo="$work/$1"
    git init -q "$repo"
    git -C "$repo" config user.name test
    git -C "$repo" config user.email test@example.invalid
    cp "$top/.clang-format-version" "$repo/"
    printf 'int  main(void)  {return 0;}\n' >"$repo/a.c"
    git -C "$repo" add a.c
}

# run_hook [VAR=value ...]: run the hook in $repo; sets $status.
run_hook() {
    status=0
    (cd "$repo" && env CLANG_FORMAT="$fake" FAKE_CF_VERSION="$want" "$@" sh "$hook") \
        >"$work/out" 2>&1 || status=$?
}

staged() { git -C "$repo" cat-file blob ":$1"; }

# 1. Success: the staged blob and the working copy are both reformatted.
new_repo format
run_hook
if [ "$status" -eq 0 ] &&
    [ "$(staged a.c)" = 'int main(void) {return 0;}' ] &&
    [ "$(cat "$repo/a.c")" = 'int main(void) {return 0;}' ]; then
    pass "reformats the staged file and the working copy"
else
    fail "reformats the staged file and the working copy (status $status)"
fi

# 2. Formatter fails on the staged blob: the hook fails, nothing changes.
new_repo fail-staged
before=$(git -C "$repo" rev-parse :a.c)
run_hook FAKE_CF_FAIL=1
if [ "$status" -ne 0 ] &&
    [ "$(git -C "$repo" rev-parse :a.c)" = "$before" ] &&
    [ "$(cat "$repo/a.c")" = 'int  main(void)  {return 0;}' ]; then
    pass "formatter failure leaves the index and working copy unchanged"
else
    fail "formatter failure leaves the index and working copy unchanged (status $status, staged: '$(staged a.c)')"
fi

# 3. Formatter fails only on the working copy: the index is still unchanged.
new_repo fail-inplace
before=$(git -C "$repo" rev-parse :a.c)
run_hook FAKE_CF_FAIL_INPLACE=1
if [ "$status" -ne 0 ] && [ "$(git -C "$repo" rev-parse :a.c)" = "$before" ]; then
    pass "working-copy formatter failure leaves the index unchanged"
else
    fail "working-copy formatter failure leaves the index unchanged (status $status, staged: '$(staged a.c)')"
fi

# 4. Wrong clang-format version: refused before anything is formatted.
new_repo wrong-version
before=$(git -C "$repo" rev-parse :a.c)
run_hook FAKE_CF_VERSION=18.1.3
if [ "$status" -ne 0 ] && [ "$(git -C "$repo" rev-parse :a.c)" = "$before" ] &&
    grep -q "clang-format $want is required" "$work/out"; then
    pass "rejects a clang-format version other than $want"
else
    fail "rejects a clang-format version other than $want (status $status)"
fi

# 5. Partially staged file: unstaged edits stay out of the index.
new_repo partial
printf 'int  main(void)  {return 0;}\nint  unstaged;\n' >"$repo/a.c"
run_hook
if [ "$status" -eq 0 ] && [ "$(staged a.c)" = 'int main(void) {return 0;}' ]; then
    pass "unstaged edits do not leak into the index"
else
    fail "unstaged edits do not leak into the index (status $status, staged: '$(staged a.c)')"
fi

# 6. End to end: a failing formatter aborts git commit and stages nothing.
new_repo commit
git -C "$repo" config core.hooksPath "$top/.githooks"
before=$(git -C "$repo" rev-parse :a.c)
if (cd "$repo" && CLANG_FORMAT="$fake" FAKE_CF_VERSION="$want" FAKE_CF_FAIL=1 \
    git commit -q -m test) >"$work/out" 2>&1; then
    fail "git commit is aborted by a formatter failure (commit succeeded)"
elif [ "$(git -C "$repo" rev-parse :a.c)" = "$before" ] &&
    ! git -C "$repo" rev-parse -q --verify HEAD >/dev/null; then
    pass "git commit is aborted by a formatter failure with the index intact"
else
    fail "git commit is aborted by a formatter failure with the index intact (staged: '$(staged a.c)')"
fi

if [ "$failures" -ne 0 ]; then
    echo "$failures pre-commit hook test(s) failed" >&2
    exit 1
fi
echo "All pre-commit hook tests passed."
