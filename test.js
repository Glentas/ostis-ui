<script type="module">
    const {ScType, ScTemplate, ScEventType, ScEventSubscriptionParams, ScClient, ScConstruction, ScLinkContent, ScLinkContentType, ScHelper} = sc;

    const SC_SERVER_URL = "ws://localhost:8090/ws_json";
    const client = globalThis.client ?? new ScClient(SC_SERVER_URL);
    // CSS property -> attribute class keynode
    const DEFAULT_MAP = [
    ["z-index", "concept_ui_order"],
    ["opacity", "concept_ui_opacity"],
    ["background-color", "concept_ui_background_color"],
    ["color", "concept_ui_color"],
    ["border-color", "concept_ui_border_color"],
    ["border-radius", "concept_ui_corner_radius"],
    ["font-size", "concept_ui_font_size"],
    ["font-weight", "concept_ui_font_weight"],
    ["text-align", "concept_ui_text_align"],
    ];

    // before-event fires prior to commit: re-read twice to survive a slow transaction
    const REPAINT_DELAYS_MS = [30, 250];

    function toCssValue(prop, data)
    {
        if (data === null || data === undefined) return "";
    if (typeof data === "number")
    {
            return /color/i.test(prop)
                ? "#" + (data >>> 0).toString(16).padStart(6, "0")
    : String(data);
        }
    return String(data).trim();
    }

    async function resolveComponent(compId, relId = "nrel_ui_id")
    {
        const kn = await client.resolveKeynodes([{id: relId, type: ScType.Unknown }]);
    const nrel = kn[relId];
    if (!nrel?.isValid()) throw `no relation such as ${relId}`;

    const [links] = await client.searchLinksByContents([compId]);

    for (const link of links ?? [])
    {
            const t = new ScTemplate();
    t.quintuple(
    [ScType.VarNode, "_comp"],
    ScType.VarCommonArc,
    link,
    ScType.VarPermPosArc,
    nrel,
    );
    const found = await client.searchByTemplate(t);
    if (found.length) return found[0].get("_comp");
        }
    return null;
    }

    async function findAttributeNodes(comp)
    {
        const t = new ScTemplate();
    t.triple([ScType.VarNode, "_node"], ScType.VarConnector, comp);

    const found = await client.searchByTemplate(t);

    const unique = new Map();
    for (const r of found)
    {
            const node = r.get("_node");
    if (node?.isValid()) unique.set(node.value, node);
        }
    return new Set(unique.values());
    }

    async function buildValueMap(nodes, myMap)
    {
        const ids = ["nrel_ui_value", ...myMap.map(([, classId]) => classId)];
        const kn = await client.resolveKeynodes(ids.map(id => ({id, type: ScType.Unknown })));

        const missing = ids.filter(id => !kn[id]?.isValid());
    if (missing.length) throw `keynodes not found: ${missing.join(", ")}`;

    const nrelValue = kn["nrel_ui_value"];
        const nodeValues = new Set([...nodes].map(n => n.value));
    const newMap = [];
    const unresolved = [];

    for (const [cssProp, classId] of myMap)
    {
            // class -> node, node => nrel_ui_value: valueLink  (single query per class)
            const t = new ScTemplate();
    t.triple(kn[classId], ScType.VarConnector, [ScType.VarNode, "_node"]);
    t.quintuple(
    "_node",
    ScType.VarCommonArc,
    [ScType.VarNodeLink, "_value"],
    ScType.VarPermPosArc,
    nrelValue,
    );

    const found = await client.searchByTemplate(t);
            const hit = found.find(r => nodeValues.has(r.get("_node")?.value));

    if (!hit)
    {
        unresolved.push(classId);
    continue;
            }

    const linkAddr = hit.get("_value");
    if (!linkAddr?.isValid())
    {
        unresolved.push(classId);
    continue;
            }

    newMap.push({linkAddr, cssProp});
        }

    if (unresolved.length)
    console.warn(`[ui-bind] unresolved attributes: ${unresolved.join(", ")}`);

    return newMap;
    }

    async function bindElement(elementId, myMap = DEFAULT_MAP)
    {
        if (!document.getElementById(elementId)) throw `element #${elementId} not found`;
    if (!Array.isArray(myMap) || !myMap.length) throw "myMap must be a non-empty array of pairs";

    const seenProps = new Set();
    for (const [cssProp] of myMap)
    {
            if (seenProps.has(cssProp)) throw `duplicate CSS property in myMap: ${cssProp}`;
    seenProps.add(cssProp);
        }

    const comp = await resolveComponent(elementId);
    if (!comp) throw `component "${elementId}" not found in KB`;

    const nodes = await findAttributeNodes(comp);
    const valueMap = await buildValueMap(nodes, myMap);
    if (!valueMap.length) throw `no attributes resolved for "${elementId}"`;

        // resolve the node on every write: the interface may re-render it
        const apply = (entry, content) =>
    {
            const el = document.getElementById(elementId);
    if (el) el.style.setProperty(entry.cssProp, toCssValue(entry.cssProp, content.data));
        };

        const paint = async (entry) =>
    {
            const [content] = await client.getLinkContents([entry.linkAddr]);
    if (content) apply(entry, content);
        };

        // initial paint: one batched read, response order matches request order
        const contents = await client.getLinkContents(valueMap.map(e => e.linkAddr));
        valueMap.forEach((entry, i) => contents[i] && apply(entry, contents[i]));

    const timers = new Map();
        const params = valueMap.map(entry => new ScEventSubscriptionParams(
    entry.linkAddr,
    ScEventType.BeforeChangeLinkContent,
            () =>
    {
                const key = entry.cssProp;   // unique per element, unlike a possibly shared link
                (timers.get(key) ?? []).forEach(id => clearTimeout(id));
                timers.set(key, REPAINT_DELAYS_MS.map(delay => setTimeout(() =>
    {
        paint(entry).catch(err => console.warn("[ui-bind] paint:", err));
                }, delay)));
            },
    ));

    const subs = await client.createElementaryEventSubscriptions(params);
        const valid = subs.filter(s => s.IsValid());
    if (!valid.length) throw `server rejected all subscriptions for "${elementId}"`;
    if (valid.length !== subs.length)
    console.warn(`[ui-bind] ${subs.length - valid.length} subscription(s) rejected`);

    let disposed = false;

    return {
        elementId,
        comp,
        valueMap,
        dispose: async () =>
    {
                if (disposed) return;
    disposed = true;
                timers.forEach(list => list.forEach(id => clearTimeout(id)));
    timers.clear();
                await client.destroyElementaryEventSubscriptions(valid.map(s => s.id));
            },
        };
    }
    await bindElement("ex_trigger_cmp_6");
    await bindElement("ex_trigger_cmp_8");
    await bindElement("ex_trigger_cmp_10");
    await bindElement("ex_trigger_cmp_16");
    await bindElement("ex_trigger_cmp_20");
</script>