Install this recovery-aware firmware **first**, without an asset change (USB
firmware only or manual firmware upload). Boot and confirm it before shipping
paired releases. An older image cannot replay this journal. Do not downgrade
across the bridge with a pending transaction or erase NVS independently.

The installer stages only changed files under /.ota. An interrupted download
is discarded, never retargeted to a newer release. Retry explicitly. Only a
boot of the requested version activates a paired set. Old files remain there
until boot confirmation; a boot into the previous image restores them.
A standalone refresh activates on restart. The previous asset version in NVS
remains authoritative until commit. Between staging and reboot, the web
panel returns HTTP 409 for project saves, asset uploads, rename, delete,
revision cleanup and restores selecting either project group. Export,
preview and restores excluding both project groups remain available.
Restart before retrying edits. Verify power cuts at each rename and
bootloader rollback on a spare
board before deployment; host decision tests do not exercise flash durability.

Install an inventory-aware bridge before relying on installed fingerprints.
The first legacy upgrade uses committed release baselines. Both refresh and
paired updates stage a new ownership list and keep the previous list through
rollback. Never edit or remove `/.maclock-stock-v1` or its NVS digest by hand.
An inventory verification failure calls for preserving the volume and checking
its provenance, not formatting it. Legacy journals with no staged inventory
still complete normally.

Refresh is the explicit deep check: it hashes installed entries against the
release, preserving edited project files. Boot checks existence only for the
fallback and selected bundled projects plus the completion schema. Automatic
repair retries after 30 and 60 seconds online, then requires manual refresh.
Budgeting includes staged blocks, rename metadata, new directory pairs, index
and eight spare blocks. The latter is a conservative allowance, not a measured
guarantee; measure free-space low water on the target flash before release.
