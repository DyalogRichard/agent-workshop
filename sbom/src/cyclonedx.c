#include "cyclonedx.h"
#include "json.h"

#define SCHEMA_URL "http://cyclonedx.org/schema/bom-1.7.schema.json"

static jnode *licenses_node(const component_t *c)
{
    if (c->licence_id) {
        jnode *lic = jobj();
        jobj_add(lic, "id", jstr(c->licence_id));
        jnode *entry = jobj();
        jobj_add(entry, "license", lic);
        jnode *a = jarr();
        jarr_add(a, entry);
        return a;
    }
    if (c->licence_expression) {
        jnode *entry = jobj();
        jobj_add(entry, "expression", jstr(c->licence_expression));
        jnode *a = jarr();
        jarr_add(a, entry);
        return a;
    }
    if (c->licence_text) {
        jnode *lic = jobj();
        jobj_add(lic, "name", jstr(c->licence_text));
        if (c->licence_url)
            jobj_add(lic, "url", jstr(c->licence_url));
        jnode *entry = jobj();
        jobj_add(entry, "license", lic);
        jnode *a = jarr();
        jarr_add(a, entry);
        return a;
    }
    return NULL;
}

static void add_extref(jnode **a, const char *url, const char *type)
{
    if (!*a)
        *a = jarr();
    jnode *o = jobj();
    jobj_add(o, "url", jstr(url));
    jobj_add(o, "type", jstr(type));
    jarr_add(*a, o);
}

static jnode *extrefs_node(const component_t *c)
{
    jnode *a = NULL;
    if (c->website)
        add_extref(&a, c->website, "website");
    if (c->notices)
        add_extref(&a, c->notices, "advisories");
    return a;
}

static jnode *component_node(const component_t *c)
{
    jnode *o = jobj();
    jobj_add(o, "type", jstr(comp_type_string(c->type)));
    jobj_add(o, "bom-ref", jstr(c->id));
    jobj_add(o, "name", jstr(c->name));
    if (c->publisher)
        jobj_add(o, "publisher", jstr(c->publisher));
    if (c->version)
        jobj_add(o, "version", jstr(c->version));
    if (c->description)
        jobj_add(o, "description", jstr(c->description));
    jnode *lic = licenses_node(c);
    if (lic)
        jobj_add(o, "licenses", lic);
    if (c->copyright)
        jobj_add(o, "copyright", jstr(c->copyright));
    if (c->cpe)
        jobj_add(o, "cpe", jstr(c->cpe));
    if (c->purl)
        jobj_add(o, "purl", jstr(c->purl));
    jnode *er = extrefs_node(c);
    if (er)
        jobj_add(o, "externalReferences", er);
    return o;
}

int cyclonedx_write(FILE *out, const comp_list_t *l, const sbom_options_t *opt)
{
    jnode *root = jobj();
    jobj_add(root, "$schema", jstr(SCHEMA_URL));
    jobj_add(root, "bomFormat", jstr("CycloneDX"));
    jobj_add(root, "specVersion", jstr("1.7"));
    if (opt->serial_number && opt->serial_number[0])
        jobj_add(root, "serialNumber", jstr(opt->serial_number));
    jobj_add(root, "version", jint(1));

    jnode *md = jobj();
    if (opt->timestamp && opt->timestamp[0])
        jobj_add(md, "timestamp", jstr(opt->timestamp));
    jnode *tool = jobj();
    jobj_add(tool, "type", jstr("application"));
    jobj_add(tool, "name", jstr(opt->tool_name ? opt->tool_name : "sbom"));
    if (opt->tool_version)
        jobj_add(tool, "version", jstr(opt->tool_version));
    jnode *toolarr = jarr();
    jarr_add(toolarr, tool);
    jnode *tools = jobj();
    jobj_add(tools, "components", toolarr);
    jobj_add(md, "tools", tools);
    if (l->count > 0)
        jobj_add(md, "component", component_node(l->items[0]));
    jobj_add(root, "metadata", md);

    jnode *comps = jarr();
    for (size_t i = 1; i < l->count; i++)
        jarr_add(comps, component_node(l->items[i]));
    jobj_add(root, "components", comps);

    jnode *deps = jarr();
    for (size_t i = 0; i < l->count; i++) {
        const component_t *c = l->items[i];
        jnode *d = jobj();
        jobj_add(d, "ref", jstr(c->id));
        if (c->depends_on_count > 0) {
            jnode *da = jarr();
            for (size_t k = 0; k < c->depends_on_count; k++)
                jarr_add(da, jstr(c->depends_on[k]));
            jobj_add(d, "dependsOn", da);
        }
        jarr_add(deps, d);
    }
    jobj_add(root, "dependencies", deps);

    jwrite(out, root);
    jfree(root);
    return 0;
}
