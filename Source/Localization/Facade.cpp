#include "Localization/Facade.hpp"

#include "Localization/Catalog.hpp"
#include "Localization/MessageCatalog.hpp"

#include <memory>
#include <utility>

namespace shuba::localization {
class Localization::Impl final {
public:
	explicit Impl(LocalizationInitialization initialization_value)
		: initialization_state(std::move(initialization_value)) {}

	LocalizationInitialization initialization_state;
	std::shared_ptr<const detail::Catalog> russian_catalog;
};

namespace {
[[nodiscard]] LocalizationInitialization english_initialization(
	Language requested_language, std::vector<LocalizationIssue> issues = {}) {
	return LocalizationInitialization{.requested_language = requested_language,
									  .active_language	  = Language::English,
									  .issues			  = std::move(issues)};
}
}	 // namespace

bool LocalizationInitialization::using_russian_catalog() const noexcept {
	return active_language == Language::Russian;
}

Localization::Localization(std::unique_ptr<Impl> implementation_value)
	: implementation(std::move(implementation_value)) {}

Localization Localization::make_english(Language requested_language,
										std::vector<LocalizationIssue> issues) {
	return Localization{std::make_unique<Impl>(
		english_initialization(requested_language, std::move(issues)))};
}

Localization::Localization(Localization&&) noexcept			   = default;
Localization& Localization::operator=(Localization&&) noexcept = default;
Localization::~Localization()								   = default;

const LocalizationInitialization& Localization::initialization()
	const noexcept {
	return implementation->initialization_state;
}

std::string Localization::text(MessageId message) const {
	const detail::StaticMessage& definition = detail::static_message(message);
	return translate_message(definition.context, definition.english);
}

std::string Localization::recovery_action_label(
	ui::RecoveryAction action) const {
	return text(detail::recovery_action_message(action));
}

std::string Localization::translate_message(std::string_view context,
											std::string_view english) const {
	if (implementation->russian_catalog == nullptr)
		return std::string{english};
	return implementation->russian_catalog->pgettext(context, english);
}

std::string Localization::translate_plural_message(std::string_view context,
												   std::string_view singular,
												   std::string_view plural,
												   std::uint64_t count) const {
	if (implementation->russian_catalog == nullptr)
		return std::string{count == 1U ? singular : plural};
	return implementation->russian_catalog->npgettext(context, singular, plural,
													  count);
}

Localization make_localization(Language language,
							   std::string_view russian_catalog_bytes) {
	if (language == Language::English)
		return Localization::make_english(language);

	const detail::CatalogLoadResult loaded =
		detail::load_catalog(russian_catalog_bytes);
	if (!loaded.accepted()) {
		std::vector<LocalizationIssue> issues;
		issues.reserve(loaded.issues.size());
		for (const detail::CatalogIssue& issue : loaded.issues)
			issues.push_back(LocalizationIssue{
				.code			   = issue.code,
				.technical_details = issue.technical_details});
		return Localization::make_english(language, std::move(issues));
	}

	std::unique_ptr<Localization::Impl> implementation =
		std::make_unique<Localization::Impl>(
			LocalizationInitialization{.requested_language = language,
									   .active_language = Language::Russian});
	implementation->russian_catalog = loaded.catalog;
	return Localization{std::move(implementation)};
}
}	 // namespace shuba::localization
