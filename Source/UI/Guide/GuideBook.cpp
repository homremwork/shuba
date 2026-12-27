#include "UI/Guide/GuideBook.hpp"

#include "Catalog/Search.hpp"
#include "Localization/Facade.hpp"

#include <algorithm>
#include <array>
#include <functional>
#include <string>
#include <string_view>

namespace shuba::ui {
namespace {
using Page	  = GuidePage;
using Target  = GuideTarget;
using Message = localization::MessageId;
using Topic	  = GuideTopic;

constexpr std::array overview_steps{
	GuideStep{Page::Catalog, Target::Help, Message::GuideTitleWelcome,
			  Message::GuideTextWelcome},
	GuideStep{Page::Catalog, Target::Add, Message::GuideTitleFirstItem,
			  Message::GuideTextFirstItem},
	GuideStep{Page::Catalog, Target::Storages, Message::GuideTitlePlaces,
			  Message::GuideTextPlaces},
	GuideStep{Page::Catalog, Target::Search, Message::GuideTitleLookUp,
			  Message::GuideTextLookUp},
	GuideStep{Page::Catalog, Target::More, Message::GuideTitlePrivate,
			  Message::GuideTextPrivate},
	GuideStep{Page::Catalog, Target::Help, Message::GuideTitleAnytime,
			  Message::GuideTextAnytime},
};

constexpr std::array new_item_steps{
	GuideStep{Page::Catalog, Target::Add, Message::GuideTitleStartItem,
			  Message::GuideTextStartItem},
	GuideStep{Page::Add, Target::NewItem, Message::GuideTitleChooseItem,
			  Message::GuideTextChooseItem},
	GuideStep{Page::ItemForm, Target::Name, Message::GuideTitleItemName,
			  Message::GuideTextItemName},
	GuideStep{Page::ItemForm, Target::Classification,
			  Message::GuideTitleCategory, Message::GuideTextCategory},
	GuideStep{Page::ItemForm, Target::AddPhotos,
			  Message::GuideTitleOptionalPhotos,
			  Message::GuideTextOptionalPhotos},
	GuideStep{Page::ItemForm, Target::AssignStorage, Message::GuideTitleLocate,
			  Message::GuideTextLocate},
	GuideStep{Page::ItemForm, Target::Status, Message::GuideTitleStatus,
			  Message::GuideTextStatus},
	GuideStep{Page::ItemForm, Target::Tags, Message::GuideTitleTags,
			  Message::GuideTextTags},
	GuideStep{Page::ItemForm, Target::Save, Message::GuideTitleSaveItem,
			  Message::GuideTextSaveItem},
};

constexpr std::array new_storage_steps{
	GuideStep{Page::Catalog, Target::Add, Message::GuideTitleStartStorage,
			  Message::GuideTextStartStorage},
	GuideStep{Page::Add, Target::NewStorage, Message::GuideTitleChooseStorage,
			  Message::GuideTextChooseStorage},
	GuideStep{Page::StorageForm, Target::Name, Message::GuideTitleStorageName,
			  Message::GuideTextStorageName},
	GuideStep{Page::StorageForm, Target::Classification,
			  Message::GuideTitleStorageType, Message::GuideTextStorageType},
	GuideStep{Page::StorageForm, Target::AssignStorage,
			  Message::GuideTitleParent, Message::GuideTextParent},
	GuideStep{Page::StorageForm, Target::Location,
			  Message::GuideTitleStorageHint, Message::GuideTextStorageHint},
	GuideStep{Page::StorageForm, Target::Save, Message::GuideTitleSaveStorage,
			  Message::GuideTextSaveStorage},
};

constexpr std::array find_steps{
	GuideStep{Page::Catalog, Target::Search, Message::GuideTitleSearch,
			  Message::GuideTextSearch},
	GuideStep{Page::Catalog, Target::Sort, Message::GuideTitleSort,
			  Message::GuideTextSort},
	GuideStep{Page::Catalog, Target::Filters, Message::GuideTitleOpenFilters,
			  Message::GuideTextOpenFilters},
	GuideStep{Page::Filters, Target::Categories,
			  Message::GuideTitleFilterCategories,
			  Message::GuideTextFilterCategories},
	GuideStep{Page::Filters, Target::Statuses,
			  Message::GuideTitleFilterStatuses,
			  Message::GuideTextFilterStatuses},
	GuideStep{Page::Filters, Target::FilterStorage,
			  Message::GuideTitleFilterPlace, Message::GuideTextFilterPlace},
	GuideStep{Page::Filters, Target::PhotoFilter,
			  Message::GuideTitleFilterPhotos, Message::GuideTextFilterPhotos},
	GuideStep{Page::Filters, Target::Apply, Message::GuideTitleApply,
			  Message::GuideTextApply},
	GuideStep{Page::Catalog, Target::AppliedFilters,
			  Message::GuideTitleFilterRemove, Message::GuideTextFilterRemove},
	GuideStep{Page::Catalog, Target::ResetSearch,
			  Message::GuideTitleCatalogReset, Message::GuideTextCatalogReset},
};

constexpr std::array organize_steps{
	GuideStep{Page::Catalog, Target::Storages, Message::GuideTitleOpenPlaces,
			  Message::GuideTextOpenPlaces},
	GuideStep{Page::Storages, Target::StorageFilters,
			  Message::GuideTitleStorageFilters,
			  Message::GuideTextStorageFilters},
	GuideStep{Page::Storages, Target::Record, Message::GuideTitleStorageCard,
			  Message::GuideTextStorageCard},
	GuideStep{Page::Storage, Target::AddHere, Message::GuideTitleAddHere,
			  Message::GuideTextAddHere},
	GuideStep{Page::Storage, Target::AddNested, Message::GuideTitleNest,
			  Message::GuideTextNest},
	GuideStep{Page::Storage, Target::Scope, Message::GuideTitleScope,
			  Message::GuideTextScope},
	GuideStep{Page::Storage, Target::Edit, Message::GuideTitleMovePlace,
			  Message::GuideTextMovePlace},
	GuideStep{Page::ItemForm, Target::AssignStorage,
			  Message::GuideTitleMoveItem, Message::GuideTextMoveItem},
	GuideStep{Page::Add, Target::AddLocation, Message::GuideTitleAddLocation,
			  Message::GuideTextAddLocation},
};

constexpr std::array edit_steps{
	GuideStep{Page::Catalog, Target::Record, Message::GuideTitleSelectItem,
			  Message::GuideTextSelectItem},
	GuideStep{Page::Item, Target::StorageLink, Message::GuideTitleFollowPlace,
			  Message::GuideTextFollowPlace},
	GuideStep{Page::Item, Target::Edit, Message::GuideTitleEditItem,
			  Message::GuideTextEditItem},
	GuideStep{Page::EditItem, Target::Tags, Message::GuideTitleEditTags,
			  Message::GuideTextEditTags},
	GuideStep{Page::EditItem, Target::ClearTags, Message::GuideTitleClearTags,
			  Message::GuideTextClearTags},
	GuideStep{Page::ClearTags, Target::KeepTags, Message::GuideTitleKeepTags,
			  Message::GuideTextKeepTags},
	GuideStep{Page::EditItem, Target::Notes, Message::GuideTitleNotes,
			  Message::GuideTextNotes},
	GuideStep{Page::EditItem, Target::Cancel, Message::GuideTitleDiscard,
			  Message::GuideTextDiscard},
	GuideStep{Page::Discard, Target::ContinueDraft,
			  Message::GuideTitleContinueDraft,
			  Message::GuideTextContinueDraft},
	GuideStep{Page::Discard, Target::DiscardDraft,
			  Message::GuideTitleDiscardDraft, Message::GuideTextDiscardDraft},
	GuideStep{Page::EditItem, Target::Save, Message::GuideTitleKeepEdits,
			  Message::GuideTextKeepEdits},
};

constexpr std::array photos_steps{
	GuideStep{Page::Add, Target::StartWithPhotos,
			  Message::GuideTitleStartWithPhotos,
			  Message::GuideTextStartWithPhotos},
	GuideStep{Page::ItemForm, Target::AddPhotos, Message::GuideTitlePhotoPick,
			  Message::GuideTextPhotoPick},
	GuideStep{Page::Pending, Target::PhotoResult,
			  Message::GuideTitlePhotoResult, Message::GuideTextPhotoResult},
	GuideStep{Page::Pending, Target::Pending, Message::GuideTitlePhotoDraft,
			  Message::GuideTextPhotoDraft},
	GuideStep{Page::Pending, Target::DraftMain, Message::GuideTitleDraftMain,
			  Message::GuideTextDraftMain},
	GuideStep{Page::Pending, Target::DraftRemove,
			  Message::GuideTitleDraftRemove, Message::GuideTextDraftRemove},
	GuideStep{Page::Pending, Target::DraftClear, Message::GuideTitleDraftClear,
			  Message::GuideTextDraftClear},
	GuideStep{Page::ClearDraft, Target::KeepPending,
			  Message::GuideTitleKeepPending, Message::GuideTextKeepPending},
	GuideStep{Page::Item, Target::AddPhotos, Message::GuideTitlePhotoStored,
			  Message::GuideTextPhotoStored},
	GuideStep{Page::Item, Target::Carousel, Message::GuideTitlePhotoOpen,
			  Message::GuideTextPhotoOpen},
	GuideStep{Page::Item, Target::AlbumExport, Message::GuideTitleQuickJpeg,
			  Message::GuideTextQuickJpeg},
	GuideStep{Page::Viewer, Target::Zoom, Message::GuideTitlePhotoZoom,
			  Message::GuideTextPhotoZoom},
	GuideStep{Page::Viewer, Target::Rotate, Message::GuideTitlePhotoRotate,
			  Message::GuideTextPhotoRotate},
	GuideStep{Page::Viewer, Target::SetMain, Message::GuideTitlePhotoMain,
			  Message::GuideTextPhotoMain},
	GuideStep{Page::Viewer, Target::PhotoExport, Message::GuideTitlePhotoExport,
			  Message::GuideTextPhotoExport},
	GuideStep{Page::Viewer, Target::PhotoInfo, Message::GuideTitlePhotoInfo,
			  Message::GuideTextPhotoInfo},
	GuideStep{Page::PhotoUnavailable, Target::RetryPhoto,
			  Message::GuideTitleRetryPhoto, Message::GuideTextRetryPhoto},
	GuideStep{Page::Viewer, Target::PhotoDelete, Message::GuideTitlePhotoDelete,
			  Message::GuideTextPhotoDelete},
	GuideStep{Page::DeletePhoto, Target::KeepPhoto,
			  Message::GuideTitlePhotoKeep, Message::GuideTextPhotoKeep},
	GuideStep{Page::DeletePhoto, Target::ConfirmDelete,
			  Message::GuideTitleDeleteNow, Message::GuideTextDeleteNow},
};

constexpr std::array sell_steps{
	GuideStep{Page::Item, Target::Edit, Message::GuideTitleSaleStart,
			  Message::GuideTextSaleStart},
	GuideStep{Page::EditItem, Target::Listing, Message::GuideTitleListing,
			  Message::GuideTextListing},
	GuideStep{Page::Listing, Target::ListingUrl, Message::GuideTitleListingUrl,
			  Message::GuideTextListingUrl},
	GuideStep{Page::Listing, Target::ListedDate, Message::GuideTitleListingDate,
			  Message::GuideTextListingDate},
	GuideStep{Page::Listing, Target::AskingPrice, Message::GuideTitleAsking,
			  Message::GuideTextAsking},
	GuideStep{Page::EditItem, Target::Status, Message::GuideTitleMarkSold,
			  Message::GuideTextMarkSold},
	GuideStep{Page::EditItem, Target::Finance, Message::GuideTitleFinance,
			  Message::GuideTextFinance},
	GuideStep{Page::Finance, Target::AcquiredOn, Message::GuideTitleAcquired,
			  Message::GuideTextAcquired},
	GuideStep{Page::Finance, Target::AcquisitionCost, Message::GuideTitleCost,
			  Message::GuideTextCost},
	GuideStep{Page::Finance, Target::OriginalPrice,
			  Message::GuideTitleOriginalPrice,
			  Message::GuideTextOriginalPrice},
	GuideStep{Page::Finance, Target::SalePrice, Message::GuideTitleSalePrice,
			  Message::GuideTextSalePrice},
	GuideStep{Page::Finance, Target::Expenses, Message::GuideTitleExpenses,
			  Message::GuideTextExpenses},
	GuideStep{Page::Finance, Target::Profit, Message::GuideTitleProfit,
			  Message::GuideTextProfit},
	GuideStep{Page::Finance, Target::Save, Message::GuideTitleSaleSave,
			  Message::GuideTextSaleSave},
};

constexpr std::array archive_steps{
	GuideStep{Page::EditItem, Target::Status, Message::GuideTitleArchiveItem,
			  Message::GuideTextArchiveItem},
	GuideStep{Page::EditStorage, Target::Archive,
			  Message::GuideTitleArchiveStorage,
			  Message::GuideTextArchiveStorage},
	GuideStep{Page::Filters, Target::Archived, Message::GuideTitleArchiveFilter,
			  Message::GuideTextArchiveFilter},
	GuideStep{Page::Storages, Target::StorageFilters,
			  Message::GuideTitleArchivePlace, Message::GuideTextArchivePlace},
	GuideStep{Page::EditItem, Target::Status, Message::GuideTitleArchiveRestore,
			  Message::GuideTextArchiveRestore},
};

constexpr std::array backup_steps{
	GuideStep{Page::Catalog, Target::More, Message::GuideTitleBackupStart,
			  Message::GuideTextBackupStart},
	GuideStep{Page::More, Target::Recovery, Message::GuideTitleBackupOpen,
			  Message::GuideTextBackupOpen},
	GuideStep{Page::Backup, Target::Export, Message::GuideTitleBackupExport,
			  Message::GuideTextBackupExport},
	GuideStep{Page::Backup, Target::Import, Message::GuideTitleBackupImport,
			  Message::GuideTextBackupImport},
	GuideStep{Page::Review, Target::Review, Message::GuideTitleBackupReview,
			  Message::GuideTextBackupReview},
	GuideStep{Page::Review, Target::CancelImport,
			  Message::GuideTitleBackupCancel, Message::GuideTextBackupCancel},
	GuideStep{Page::ReviewRisk, Target::AcknowledgeImport,
			  Message::GuideTitleBackupRisk, Message::GuideTextBackupRisk},
	GuideStep{Page::Review, Target::Replace, Message::GuideTitleBackupReplace,
			  Message::GuideTextBackupReplace},
};

constexpr std::array recovery_steps{
	GuideStep{Page::Warning, Target::Warning, Message::GuideTitleReviewIssue,
			  Message::GuideTextReviewIssue},
	GuideStep{Page::Damaged, Target::Report, Message::GuideTitleInspect,
			  Message::GuideTextInspect},
	GuideStep{Page::IssueList, Target::AffectedRecord,
			  Message::GuideTitleAffected, Message::GuideTextAffected},
	GuideStep{Page::EditItem, Target::AssignStorage,
			  Message::GuideTitleBrokenPlace, Message::GuideTextBrokenPlace},
	GuideStep{Page::IssueList, Target::IssueDetails,
			  Message::GuideTitleIssueDetails, Message::GuideTextIssueDetails},
	GuideStep{Page::Damaged, Target::Diagnostics,
			  Message::GuideTitleDiagnostics, Message::GuideTextDiagnostics},
	GuideStep{Page::SafeMode, Target::Retry, Message::GuideTitleRetry,
			  Message::GuideTextRetry},
	GuideStep{Page::Damaged, Target::Import, Message::GuideTitleRecover,
			  Message::GuideTextRecover},
};

constexpr std::array earlier_steps{
	GuideStep{Page::More, Target::Recovery, Message::GuideTitleLocalOpen,
			  Message::GuideTextLocalOpen},
	GuideStep{Page::Backup, Target::FindLocal, Message::GuideTitleLocalFind,
			  Message::GuideTextLocalFind},
	GuideStep{Page::History, Target::LocalCopy, Message::GuideTitleLocalPick,
			  Message::GuideTextLocalPick},
	GuideStep{Page::ReviewLocal, Target::Review, Message::GuideTitleLocalReview,
			  Message::GuideTextLocalReview},
	GuideStep{Page::ReviewLocal, Target::CancelImport,
			  Message::GuideTitleLocalCancel, Message::GuideTextLocalCancel},
	GuideStep{Page::ReviewLocalRisk, Target::AcknowledgeImport,
			  Message::GuideTitleBackupRisk, Message::GuideTextBackupRisk},
	GuideStep{Page::ReviewLocal, Target::Replace,
			  Message::GuideTitleLocalReplace, Message::GuideTextLocalReplace},
	GuideStep{Page::HistoryEmpty, Target::EmptyLocal,
			  Message::GuideTitleLocalEmpty, Message::GuideTextLocalEmpty},
};

constexpr std::array fix_steps{
	GuideStep{Page::MissingName, Target::Name, Message::GuideTitleMissingName,
			  Message::GuideTextMissingName},
	GuideStep{Page::MissingClass, Target::Classification,
			  Message::GuideTitleMissingClass, Message::GuideTextMissingClass},
	GuideStep{Page::MissingTag, Target::TagError, Message::GuideTitleMissingTag,
			  Message::GuideTextMissingTag},
	GuideStep{Page::InvalidDate, Target::FinanceError,
			  Message::GuideTitleDateError, Message::GuideTextDateError},
	GuideStep{Page::CurrencyError, Target::FinanceError,
			  Message::GuideTitleCurrencyError,
			  Message::GuideTextCurrencyError},
	GuideStep{Page::AmountError, Target::FinanceError,
			  Message::GuideTitleAmountError, Message::GuideTextAmountError},
	GuideStep{Page::OptionalWarning, Target::Save,
			  Message::GuideTitleOptionalWarning,
			  Message::GuideTextOptionalWarning},
	GuideStep{Page::ArchiveWarning, Target::Save,
			  Message::GuideTitleArchiveWarning,
			  Message::GuideTextArchiveWarning},
};

constexpr std::array work_steps{
	GuideStep{Page::WorkingPhotos, Target::Progress,
			  Message::GuideTitleWorkPhotos, Message::GuideTextWorkPhotos},
	GuideStep{Page::WorkingZip, Target::Progress, Message::GuideTitleWorkZip,
			  Message::GuideTextWorkZip},
	GuideStep{Page::WorkingPhotos, Target::CancelOperation,
			  Message::GuideTitleWorkStop, Message::GuideTextWorkStop},
	GuideStep{Page::Installing, Target::Progress, Message::GuideTitleWorkFinish,
			  Message::GuideTextWorkFinish},
};

constexpr std::array storage_find_steps{
	GuideStep{Page::Catalog, Target::ViewAll, Message::GuideTitlePlaceBridge,
			  Message::GuideTextPlaceBridge},
	GuideStep{Page::Storages, Target::Search, Message::GuideTitlePlaceSearch,
			  Message::GuideTextPlaceSearch},
	GuideStep{Page::Storages, Target::Filters, Message::GuideTitlePlaceFilters,
			  Message::GuideTextPlaceFilters},
	GuideStep{Page::StorageFilters, Target::StorageTypes,
			  Message::GuideTitlePlaceTypes, Message::GuideTextPlaceTypes},
	GuideStep{Page::StorageFilters, Target::StorageParents,
			  Message::GuideTitlePlaceParent, Message::GuideTextPlaceParent},
	GuideStep{Page::StorageFilters, Target::PhotoFilter,
			  Message::GuideTitlePlacePhotos, Message::GuideTextPlacePhotos},
	GuideStep{Page::StorageFilters, Target::Archived,
			  Message::GuideTitlePlaceArchive, Message::GuideTextPlaceArchive},
	GuideStep{Page::StorageFilters, Target::ClearFilters,
			  Message::GuideTitlePlaceClear, Message::GuideTextPlaceClear},
	GuideStep{Page::StorageFilters, Target::Apply,
			  Message::GuideTitlePlaceApply, Message::GuideTextPlaceApply},
	GuideStep{Page::Storages, Target::AppliedFilters,
			  Message::GuideTitlePlaceRemove, Message::GuideTextPlaceRemove},
	GuideStep{Page::Storages, Target::Sort, Message::GuideTitlePlaceOrder,
			  Message::GuideTextPlaceOrder},
	GuideStep{Page::Storages, Target::ResetSearch,
			  Message::GuideTitlePlaceReset, Message::GuideTextPlaceReset},
};

constexpr std::array settings_steps{
	GuideStep{Page::More, Target::Settings, Message::GuideTitleSettingsOpen,
			  Message::GuideTextSettingsOpen},
	GuideStep{Page::Settings, Target::SuggestedCurrency,
			  Message::GuideTitleSettingsCurrency,
			  Message::GuideTextSettingsCurrency},
	GuideStep{Page::Quality, Target::ExportQuality,
			  Message::GuideTitleSettingsQuality,
			  Message::GuideTextSettingsQuality},
	GuideStep{Page::Settings, Target::ResetSettings,
			  Message::GuideTitleSettingsReset,
			  Message::GuideTextSettingsReset},
	GuideStep{Page::Settings, Target::Save, Message::GuideTitleSettingsSave,
			  Message::GuideTextSettingsSave},
	GuideStep{Page::Listing, Target::CurrencyShortcut,
			  Message::GuideTitleSettingsShortcut,
			  Message::GuideTextSettingsShortcut},
	GuideStep{Page::SettingsDiscard, Target::ContinueDraft,
			  Message::GuideTitleSettingsKeep, Message::GuideTextSettingsKeep},
	GuideStep{Page::SettingsDiscard, Target::DiscardDraft,
			  Message::GuideTitleSettingsDiscard,
			  Message::GuideTextSettingsDiscard},
};

constexpr std::array chapters{
	GuideChapter{Topic::Overview, Icon::Catalog, Message::GuideTopicOverview,
				 overview_steps},
	GuideChapter{Topic::NewItem, Icon::Item, Message::GuideTopicNewItem,
				 new_item_steps},
	GuideChapter{Topic::NewStorage, Icon::Storage,
				 Message::GuideTopicNewStorage, new_storage_steps},
	GuideChapter{Topic::Find, Icon::Search, Message::GuideTopicFind,
				 find_steps},
	GuideChapter{Topic::Organize, Icon::Location, Message::GuideTopicOrganize,
				 organize_steps},
	GuideChapter{Topic::Edit, Icon::Edit, Message::GuideTopicEdit, edit_steps},
	GuideChapter{Topic::Photos, Icon::Photo, Message::GuideTopicPhotos,
				 photos_steps},
	GuideChapter{Topic::Sell, Icon::Tag, Message::GuideTopicSell, sell_steps},
	GuideChapter{Topic::Archive, Icon::Archive, Message::GuideTopicArchive,
				 archive_steps},
	GuideChapter{Topic::Backup, Icon::Backup, Message::GuideTopicBackup,
				 backup_steps},
	GuideChapter{Topic::Recovery, Icon::Warning, Message::GuideTopicRecovery,
				 recovery_steps},
	GuideChapter{Topic::Earlier, Icon::History, Message::GuideTopicLocal,
				 earlier_steps},
	GuideChapter{Topic::Fix, Icon::Warning, Message::GuideTopicFix, fix_steps},
	GuideChapter{Topic::Work, Icon::Progress, Message::GuideTopicWork,
				 work_steps},
	GuideChapter{Topic::StorageFind, Icon::Filters,
				 Message::GuideTopicStorageFind, storage_find_steps},
	GuideChapter{Topic::Settings, Icon::Settings, Message::GuideTopicSettings,
				 settings_steps},
};
static_assert(chapters.size() == static_cast<std::size_t>(Topic::Count));
constexpr bool chapters_in_topic_order() {
	for (std::size_t index = 0; index < chapters.size(); ++index)
		if (chapters[index].steps.empty()
			|| static_cast<std::size_t>(chapters[index].topic) != index)
			return false;
	return true;
}
static_assert(chapters_in_topic_order());
}	 // namespace

juce::Component* find_guide_target(juce::Component& root, GuideTarget target) {
	const auto id	= "guide." + juce::String(static_cast<int>(target));
	const auto find = [&](auto&& self,
						  juce::Component& current) -> juce::Component* {
		if (current.getComponentID() == id)
			return &current;
		for (auto* child : current.getChildren())
			if (child->isVisible())
				if (auto* found = self(self, *child))
					return found;
		return nullptr;
	};
	return find(find, root);
}

std::span<const GuideChapter> guide_chapters() {
	return chapters;
}

const GuideChapter& guide_chapter(GuideTopic topic) {
	const auto index = static_cast<std::size_t>(topic);
	return index < chapters.size() ? chapters[index] : chapters.front();
}

namespace {
std::string_view guide_term(std::string_view word) {
	using namespace std::string_view_literals;
	if (word == "jpg")
		return "jpeg";
	if (word == "sell" || word == "selling" || word == "sales")
		return "sale";
	// The guides give instructions, but Russian users often search using
	// an infinitive or a different case. Match a prefix of at least three
	// Cyrillic letters. Keep this independent of catalog search and ranking.
	for (const auto ending :
		 {"ить"sv, "ать"sv, "ять"sv, "еть"sv, "ая"sv, "ую"sv, "ой"sv, "ое"sv,
		  "ия"sv, "ии"sv, "ию"sv, "ов"sv, "ы"sv, "а"sv, "я"sv, "у"sv, "ю"sv})
		if (word.size() >= ending.size() + 6 && word.ends_with(ending))
			return word.substr(0, word.size() - ending.size());
	if (word.size() > 3 && word.ends_with('s'))
		return word.substr(0, word.size() - 1);
	return word;
}

bool starts_word(std::string_view text, std::string_view term,
				 bool whole = false) {
	auto pos = text.find(term);
	while (pos != std::string_view::npos) {
		const auto end = pos + term.size();
		if ((pos == 0 || text[pos - 1] == ' ')
			&& (!whole || end == text.size() || text[end] == ' '))
			return true;
		pos = text.find(term, pos + 1);
	}
	return false;
}

bool question_word(std::string_view word) {
	return word == "how" || word == "do" || word == "i" || word == "a"
		   || word == "to" || word == "the" || word == "как" || word == "где";
}
}	 // namespace

std::vector<GuidePosition> find_guide_steps(
	const localization::Localization& localization, std::string_view query) {
	const auto normalized = catalog::normalize_search_text(query);
	const auto terms = catalog::tokenize_normalized_search_text(normalized);
	if (terms.empty())
		return {};

	// Only the built-in guide text participates. A search must work even
	// when startup failed and there is no catalog to browse.
	const auto searchable = [&](localization::MessageId id) {
		return catalog::normalize_search_text(localization.text(id));
	};
	struct Match final {
		GuidePosition position;
		int rank{};
	};
	std::vector<Match> matches;
	for (const auto& group : guide_chapters()) {
		const auto topic = searchable(group.title);
		for (std::size_t n = 0; n < group.steps.size(); ++n) {
			const auto& step = group.steps[n];
			const auto title = searchable(step.title);
			const auto body	 = searchable(step.body);
			int rank		 = 0;
			bool matches_all = true;
			for (const auto& word : terms) {
				if (terms.size() > 1 && question_word(word))
					continue;
				const auto term = guide_term(word);
				if (starts_word(title, word, true))
					rank += 8;
				else if (starts_word(title, word))
					rank += 7;
				else if (starts_word(title, term))
					rank += 6;
				else if (starts_word(body, word, true))
					rank += 4;
				else if (starts_word(body, term))
					rank += 3;
				else if (starts_word(topic, term))
					++rank;
				else {
					matches_all = false;
					break;
				}
			}
			if (!matches_all || rank == 0)
				continue;
			if (title == normalized)
				rank += 3;
			else if (title.starts_with(normalized))
				rank += 2;
			else if (starts_word(title, normalized))
				++rank;
			matches.push_back({{group.topic, n}, rank});
		}
	}
	std::ranges::stable_sort(matches, std::greater<>{}, &Match::rank);
	std::vector<GuidePosition> results;
	results.reserve(matches.size());
	for (const auto& match : matches)
		results.push_back(match.position);
	return results;
}

GuidePosition guide_entry(GuidePage page,
						  const std::function<bool(GuideTarget)>& available) {
	if (available && (page == Page::Catalog || page == Page::Storages)) {
		const auto topic =
			page == Page::Catalog ? Topic::Find : Topic::StorageFind;
		const auto steps = guide_chapter(topic).steps;
		for (const auto target :
			 {Target::ResetSearch, Target::AppliedFilters}) {
			if (!available(target))
				continue;
			for (std::size_t index = 0; index < steps.size(); ++index)
				if (steps[index].target == target)
					return {topic, index};
		}
	}
	const auto topic = [page] {
		switch (page) {
			case Page::Add:
			case Page::ItemForm:
				return Topic::NewItem;
			case Page::StorageForm:
				return Topic::NewStorage;
			case Page::EditStorage:
				return Topic::NewStorage;
			case Page::Storage:
				return Topic::Organize;
			case Page::Storages:
			case Page::StorageFilters:
				return Topic::StorageFind;
			case Page::Item:
			case Page::EditItem:
			case Page::ClearTags:
			case Page::Discard:
				return Topic::Edit;
			case Page::Filters:
				return Topic::Find;
			case Page::Listing:
			case Page::Finance:
				return Topic::Sell;
			case Page::PendingStorage:
			case Page::Pending:
			case Page::ClearDraft:
			case Page::PhotoUnavailable:
			case Page::Viewer:
			case Page::DeletePhoto:
				return Topic::Photos;
			case Page::More:
			case Page::Backup:
			case Page::ReviewRisk:
			case Page::Review:
				return Topic::Backup;
			case Page::Warning:
			case Page::SafeMode:
			case Page::IssueList:
			case Page::Damaged:
				return Topic::Recovery;
			case Page::History:
			case Page::HistoryEmpty:
			case Page::ReviewLocal:
			case Page::ReviewLocalRisk:
				return Topic::Earlier;
			case Page::MissingName:
			case Page::MissingClass:
			case Page::MissingTag:
			case Page::InvalidDate:
			case Page::CurrencyError:
			case Page::AmountError:
			case Page::OptionalWarning:
			case Page::ArchiveWarning:
				return Topic::Fix;
			case Page::WorkingPhotos:
			case Page::WorkingZip:
			case Page::Installing:
				return Topic::Work;
			case Page::Settings:
			case Page::Quality:
			case Page::SettingsDiscard:
				return Topic::Settings;
			case Page::Catalog:
			case Page::Other:
				return Topic::Overview;
		}
		return Topic::Overview;
	}();
	const auto steps = guide_chapter(topic).steps;
	if (page == Page::EditStorage)
		page = Page::StorageForm;
	if (page == Page::PendingStorage)
		page = Page::Pending;
	std::optional<std::size_t> first;
	for (std::size_t index = 0; index < steps.size(); ++index) {
		if (steps[index].page != page)
			continue;
		if (!first)
			first = index;
		if (!available || available(steps[index].target))
			return {topic, index};
	}
	return {topic, first.value_or(0)};
}

bool show_first_run_guide(const CatalogSessionState& session) noexcept {
	return session.source
			   == CatalogSessionStartupSource::InitializedEmptyCatalog
		   && session.initialized_empty_catalog && !session.demo_catalog_active
		   && session.ready_for_browsing() && !session.degraded()
		   && session.repository.items.empty()
		   && session.repository.storages.empty();
}

GuidePage guide_page(const CatalogSessionState& session,
					 const RouteState& route, const CatalogFilterState& filters,
					 const ItemFormState& item_form,
					 const StorageFormState& storage_form,
					 const PhotoDisplayState& photo_display,
					 const BackupState& backup, bool save_warning) noexcept {
	if (route.reviewing_discard)
		return route.destination == RootDestination::Settings
				   ? Page::SettingsDiscard
				   : Page::Discard;
	if (route.destination == RootDestination::ItemForm
		|| route.destination == RootDestination::StorageForm) {
		if (photo_display.pending_delete_photo_id)
			return Page::DeletePhoto;
		const bool item = route.destination == RootDestination::ItemForm;
		if (item ? item_form.photo_deck.confirming_clear
				 : storage_form.photo_deck.confirming_clear)
			return Page::ClearDraft;
		if (item ? item_form.confirm_clear_tags
				 : storage_form.confirm_clear_tags)
			return Page::ClearTags;
		const auto& errors = item ? item_form.errors : storage_form.errors;
		if (errors.name)
			return Page::MissingName;
		if (errors.classification)
			return Page::MissingClass;
		if (errors.tag)
			return Page::MissingTag;
		if (item && item_form.finance_error) {
			switch (item_form.finance_error->issue) {
				case ItemFinanceIssue::InvalidDate:
					return Page::InvalidDate;
				case ItemFinanceIssue::MissingCurrency:
				case ItemFinanceIssue::MissingAmount:
					return Page::CurrencyError;
				case ItemFinanceIssue::InvalidAmount:
				case ItemFinanceIssue::AmountOverflow:
				case ItemFinanceIssue::TooManyFractionDigits:
					return Page::AmountError;
			}
		}
		if (save_warning)
			return item ? Page::OptionalWarning : Page::ArchiveWarning;
	}
	switch (route.destination) {
		case RootDestination::Catalog:
			return filters.panel_visible ? Page::Filters : Page::Catalog;
		case RootDestination::Storages:
			return filters.panel_visible ? Page::StorageFilters
										 : Page::Storages;
		case RootDestination::Add:
			return Page::Add;
		case RootDestination::More:
			return Page::More;
		case RootDestination::Settings:
			return route.settings_issue == CatalogSettingsIssue::Quality
					   ? Page::Quality
					   : Page::Settings;
		case RootDestination::ItemDetail:
			return Page::Item;
		case RootDestination::StorageDetail:
			return Page::Storage;
		case RootDestination::ItemForm:
			if (!item_form.pending_photos.empty()
				&& item_form.photo_deck.staged_selected)
				return Page::Pending;
			if (item_form.finance_expanded)
				return Page::Finance;
			if (item_form.listing_expanded)
				return Page::Listing;
			return item_form.mode == FormMode::Create ? Page::ItemForm
													  : Page::EditItem;
		case RootDestination::StorageForm:
			if (!storage_form.pending_photos.empty()
				&& storage_form.photo_deck.staged_selected)
				return Page::PendingStorage;
			return storage_form.mode == FormMode::Create ? Page::StorageForm
														 : Page::EditStorage;
		case RootDestination::PhotoViewer:
			if (photo_display.pending_delete_photo_id)
				return Page::DeletePhoto;
			if (photo_display.displayed_photo_id
				&& photo_display.displayed_photo_id == route.selected_photo_id
				&& (!photo_display.result.succeeded()
					|| !photo_display.result.pixels))
				return Page::PhotoUnavailable;
			return Page::Viewer;
		case RootDestination::BackupRecovery:
			if (backup.history) {
				if (backup.awaiting_acknowledgement(session))
					return Page::ReviewLocalRisk;
				if (backup.pending_import_staging)
					return Page::ReviewLocal;
				return backup.history->copies.empty() ? Page::HistoryEmpty
													  : Page::History;
			}
			if (backup.awaiting_acknowledgement(session))
				return Page::ReviewRisk;
			if (backup.pending_import_staging)
				return Page::Review;
			if (session.source
				== CatalogSessionStartupSource::StartupCrashSafeMode)
				return Page::SafeMode;
			if (backup.report.expanded && session.ready_for_browsing())
				return Page::IssueList;
			return session.degraded() || session.fatal() ? Page::Damaged
														 : Page::Backup;
	}
	return Page::Other;
}

bool same_guide_screen(GuidePage step, GuidePage live) noexcept {
	if (step == live || (step == Page::Pending && live == Page::PendingStorage))
		return true;
	const auto family = [](GuidePage page) {
		switch (page) {
			case Page::EditItem:
			case Page::Pending:
			case Page::Finance:
			case Page::Listing:
				return Page::ItemForm;
			case Page::EditStorage:
			case Page::PendingStorage:
				return Page::StorageForm;
			case Page::Warning:
				return Page::Catalog;
			case Page::Quality:
				return Page::Settings;
			case Page::ReviewRisk:
				return Page::Review;
			case Page::ReviewLocalRisk:
				return Page::ReviewLocal;
			case Page::Damaged:
			case Page::IssueList:
			case Page::SafeMode:
				return Page::Backup;
			default:
				return page;
		}
	};
	return family(step) == family(live);
}
}	 // namespace shuba::ui
