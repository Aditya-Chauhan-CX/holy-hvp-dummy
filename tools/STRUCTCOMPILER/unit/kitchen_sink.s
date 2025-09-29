include "agg.h"
include "atom.h"

extern struct Agg
extern struct AtomChar

struct KitchenSink
{
	unsigned long total;
	Agg aggregate;
	listof short ss;
	listof AtomChar molecule;
}
