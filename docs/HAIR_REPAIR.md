# AVT 0.7.0: full hair under hidden helmets

The 0.6.0 repair used `Slot(partition)` on NIF dismember partition IDs. Slot()
only accepts ARMO biped slot numbers 30-61. Hair partitions 131, 132 and 141
therefore never matched the hidden helmet's hair coverage. This explains how
the main head can be visible while the hair or top hairline stays suppressed.

The repair now explicitly maps NIF 130/230 to head, 131/132 to hair, 141 to
long hair, and 142/143 to circlet/ears. It retains ordinary 30-61 partitions.
132 is a second hair partition; it must not map to body slot 32. Neck gore and
unrelated body-cap identifiers are excluded. Partition definitions were checked
against the [Niftools format schema](https://github.com/niftools/nifxml/blob/develop/nif.xml).

The FaceGen traversal repairs every matching geometry, including hairline/extra
hair meshes and their culled ancestors. If a configured hair model was omitted
entirely when loading with a helmet, the existing one-shot rebuild also triggers
for missing hair. No arbitrary hair is assigned to a naturally bald actor.

Changed partition flags are recorded with retained skin-instance pointers and
restored when armour visibility returns or the corresponding geometry changes.
Visible headgear coverage is excluded. Existing death-effect and dismembered-head
guards remain. Equipment, personal body morphs, head-part records and hair textures
are not edited.

Automated regression checks exercise the NIF-ID mapping, hair versus body slots,
visible coverage and death-body guards. In-game verification remains required for
vanilla/custom hairstyles, hairline meshes, helmets loaded before toggling, cell
changes and the return to visible armour.
