#include "duckdb/common/exception/catalog_exception.hpp"
#include "duckdb/common/json_document.hpp"
#include "duckdb/common/query_location.hpp"
#include "duckdb/common/to_string.hpp"
#include "duckdb/common/string_util.hpp"
#include "duckdb/catalog/entry_lookup_info.hpp"
#include "duckdb/planner/tableref/bound_at_clause.hpp"

namespace duckdb {

CatalogException::CatalogException(const string &msg) : Exception(ExceptionType::CATALOG, msg) {
}

CatalogException::CatalogException(const unordered_map<string, string> &extra_info, const string &msg)
    : Exception(extra_info, ExceptionType::CATALOG, msg) {
}

CatalogException CatalogException::MissingSchema(const EntryLookupInfo &lookup_info,
                                                 const vector<string> &schema_path) {
	D_ASSERT(!schema_path.empty());
	auto extra_info = Exception::InitializeExtraInfo("MISSING_SCHEMA", lookup_info.GetErrorContext().query_location);
	extra_info["name"] = lookup_info.GetEntryName();
	extra_info["type"] = CatalogTypeToString(lookup_info.GetCatalogType());
	JSONWriter writer;
	auto components = writer.CreateArray();
	for (auto &component : schema_path) {
		components.AppendString(component);
	}
	writer.SetRoot(components);
	extra_info["schema_path"] = writer.ToString(JSONWriteFlags::ALLOW_INVALID_UNICODE);
	auto schema_name = StringUtil::Join(schema_path, ".");
	auto relation_name = schema_name + "." + lookup_info.GetEntryName();
	return CatalogException(
	    extra_info, StringUtil::Format("%s with name \"%s\" does not exist because schema \"%s\" does not exist.",
	                                   CatalogTypeToString(lookup_info.GetCatalogType()), relation_name, schema_name));
}

CatalogException CatalogException::MissingEntry(const EntryLookupInfo &lookup_info, const string &suggestion) {
	auto type = lookup_info.GetCatalogType();
	auto context = lookup_info.GetErrorContext();
	auto &name = lookup_info.GetEntryName();
	auto at_clause = lookup_info.GetAtClause();

	string did_you_mean;
	if (!suggestion.empty()) {
		did_you_mean = "\nDid you mean \"" + suggestion + "\"?";
	}
	string version_info;
	if (at_clause) {
		version_info +=
		    " at " + StringUtil::Lower(at_clause->Unit().GetIdentifierName()) + " " + at_clause->GetValue().ToString();
	}

	auto extra_info = Exception::InitializeExtraInfo("MISSING_ENTRY", context.query_location);

	extra_info["name"] = name;
	extra_info["type"] = CatalogTypeToString(type);
	if (!suggestion.empty()) {
		extra_info["candidates"] = suggestion;
	}
	return CatalogException(extra_info,
	                        StringUtil::Format("%s with name %s does not exist%s!%s", CatalogTypeToString(type), name,
	                                           version_info, did_you_mean));
}

CatalogException CatalogException::MissingEntry(CatalogType type, const Identifier &name, const string &suggestion,
                                                QueryErrorContext context) {
	EntryLookupInfo lookup_info(type, QualifiedName(name), context);
	return MissingEntry(lookup_info, suggestion);
}

CatalogException CatalogException::MissingEntry(const string &type, const Identifier &name,
                                                const vector<Identifier> &suggestions, QueryErrorContext context) {
	auto extra_info = Exception::InitializeExtraInfo("MISSING_ENTRY", context.query_location);
	extra_info["error_subtype"] = "MISSING_ENTRY";
	extra_info["name"] = name.GetIdentifierName();
	extra_info["type"] = type;
	if (!suggestions.empty()) {
		extra_info["candidates"] = StringUtil::Join(suggestions, ", ");
	}
	return CatalogException(
	    extra_info, StringUtil::Format("unrecognized %s %s\n%s", type, name,
	                                   StringUtil::CandidatesErrorMessage(IdentifiersToStrings(suggestions),
	                                                                      name.GetIdentifierName(), "Did you mean")));
}

CatalogException CatalogException::EntryAlreadyExists(CatalogType type, const Identifier &name,
                                                      QueryErrorContext context) {
	auto extra_info = Exception::InitializeExtraInfo("ENTRY_ALREADY_EXISTS", QueryLocation());
	extra_info["name"] = name.GetIdentifierName();
	extra_info["type"] = CatalogTypeToString(type);
	return CatalogException(extra_info, StringUtil::Format("%s with name \"%s\" already exists!",
	                                                       CatalogTypeToString(type), name.GetIdentifierName()));
}

} // namespace duckdb
