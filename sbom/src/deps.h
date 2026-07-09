#ifndef SBOM_DEPS_H
#define SBOM_DEPS_H

#include "model.h"

/* Order components and build the dependency graph:
   - sort items by (section, sort-key, name, id); index 0 is the root;
   - invert each component's used-by into the depends_on of the referenced
     component (C used-by X means X depends on C);
   - a used-by target absent after platform filtering is dropped with a stderr
     warning, so the resulting graph has no dangling references. */
void deps_process(comp_list_t *l);

#endif
