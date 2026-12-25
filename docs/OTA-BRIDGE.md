Install this recovery-aware firmware **first**, without an asset change (USB
firmware only or manual firmware upload). Boot and confirm it before shipping
paired releases. An older image cannot replay this journal. Do not downgrade
across the bridge with a pending transaction or erase NVS independently.

The installer stages only changed files under /.ota. An interrupted download
is discarded, never retargeted to a newer release. Retry explicitly. Only a
boot of the requested version activates a paired set. Old files remain there
until boot confirmation; a boot into the previous image restores them.
A standalone refresh activates on restart. The previous asset version in NVS
remains authoritative until commit. Do not edit projects between staging and
reboot. Verify power cuts at each rename and bootloader rollback on a spare
board before deployment; host decision tests do not exercise flash durability.
