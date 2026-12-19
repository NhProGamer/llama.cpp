#include "parsers.h"

#include "log.h"

void foreach_function(const json & tools, const std::function<void(size_t, const json &)> & fn) {
    for (size_t i = 0; i < tools.size(); i++) {
        const auto & tool = tools[i];
        if (!tool.contains("type") || tool.at("type") != "function" || !tool.contains("function")) {
            LOG_INF("Skipping tool without function: %s", tool.dump(2).c_str());
            continue;
        }
        fn(i, tool);
    }
}

// A format with one tag per argument cannot say "one of these arguments is required" (Home Assistant's
// HassStartTimer: "anyOf": [{"required": ["hours"]}, {"required": ["minutes"]}, ...]). Read whole, such a
// schema has no object at its root and the tool got no arguments at all: keep the object, the arguments
// these alternatives name stay optional.
static json drop_required_alternatives(json params) {
    for (const char * key : {"anyOf", "oneOf"}) {
        if (!params.is_object() || !params.contains(key) || !params.contains("properties") || !params.at(key).is_array()) {
            continue;
        }
        const auto & alts = params.at(key);
        bool only_required = !alts.empty();
        for (size_t i = 0; i < alts.size() && only_required; i++) {
            const auto & alt = alts.at(i);
            only_required = alt.is_object() && alt.size() == 1 && alt.contains("required");
        }
        if (only_required) {
            params.erase(key);
        }
    }
    return params;
}

void foreach_parameter(const json & function, const std::function<void(size_t, const common_chat_schema_property &, const common_chat_schema_document_ptr &)> & fn) {
    auto         params = drop_required_alternatives(common_chat_tool_parameters(function));
    auto         doc    = std::make_shared<const common_chat_schema_document>(common_chat_schema_from_json(params));
    const auto * object = dynamic_cast<const common_chat_schema_object *>(doc->root.get());
    if (!object) {
        return;
    }
    for (size_t i = 0; i < object->properties.size(); i++) {
        fn(i, object->properties[i], doc);
    }
}
