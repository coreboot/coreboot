#!/usr/bin/env bash
set -euo pipefail

# git_obtain.bash
#
# Obtains a clean, recursive clone of a remote repository, while optimizing to
# not re-fetch objects that were already there.
# Execution result should be equivalent to rm -rf-ing the existing working copy
# first, then performing a clean git clone --recursive. Only faster and with
# less network traffic.

if [ $# != 3 ]; then
	echo "Usage: $0 REMOTE DEST REF"
	echo "       Clones REMOTE to DEST recursively, at commit/tag/branch REF,"
	echo "       with similar effect as rm -rf DEST && git clone --revision REF REMOTE DEST."
	exit 1
fi

REMOTE="$1"
DEST="$2"
REF="$3"

mkdir -p "$DEST"
cd "$DEST"

# Reuse an existing repository, otherwise create a fresh one.
if git rev-parse --show-toplevel &> /dev/null && \
	[[ "$(realpath "$(git rev-parse --show-toplevel)")" == "$(realpath .)" ]]
then
	echo "Reusing existing repository"
else
	echo "Running git clone"
	git clone --recurse-submodules -j5 "$REMOTE" .
fi

# Safety check to not mess up any containing repo. This should never
# happen, but better be safe than sorry.
TOPLEVEL="$(git rev-parse --show-toplevel)"
if [[ "$(realpath "$TOPLEVEL")" != "$(realpath .)" ]]; then
	echo "FATAL: $DEST is not the toplevel of a repo, refusing to continue." >&2
	exit 1
fi

git remote set-url origin "$REMOTE" 2> /dev/null || git remote add origin "$REMOTE"

# Discard all existing changes
# Note that this is not equivalent to `git reset --hard --recurse-submodules`. The latter
# detaches the HEADs and corrupts repos which have not been checked out, e.g. those with
# update=none or where fetching them has failed previously due to network issues.
git reset --hard
git submodule foreach --recursive 'git reset --hard'
git clean -ffdx
git submodule foreach --recursive 'git clean -ffdx'

# Fetch and checkout the parent repo and all submodules.
git fetch --no-tags origin "${REF#origin/}"
git checkout --detach FETCH_HEAD

# Submodule URLs might have changed in .gitmodules
git submodule sync --recursive

# There's one subtle issue that our cleaning above may have missed: If
# we're trying to go from a commit where some path existed as a submodule
# to a commit where the same path existed as part of the parent repo, then
# the cleaning steps have not removed the submodule. It needs to go, though,
# to avoid "untracked working tree files would be overwritten by checkout"
# errors. Hence, we try the update and if it fails, we deinit all submodules
# with the sledgehammer, then re-initialize them again.
git submodule update --init --recursive --checkout --jobs 5 || {
	echo "simple update failed, reinitializing all submodules"
	git submodule deinit -f --all
	git submodule update --init --recursive --checkout --jobs 5
}
