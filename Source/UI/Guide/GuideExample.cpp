#include "UI/Guide/GuideExample.hpp"

#include "Localization/Facade.hpp"
#include "UI/AppShell/ChromeComponent.hpp"
#include "UI/AppShell/ContentComponent.hpp"
#include "UI/AppShell/ScreenRenderer.hpp"
#include "UI/View/OperationPresentation.hpp"
#include "UI/View/Primitives/Palette.hpp"
#include "UI/View/Primitives/Theme.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

namespace shuba::ui {
namespace {
using Page	  = GuidePage;
using Message = localization::MessageId;

[[nodiscard]] core::StableIdentifier sample_id(std::string key) {
	return core::StableIdentifier::try_create_file_safe(std::move(key)).value();
}

// Small vector drawing for the example jacket. It lives only in memory.
[[nodiscard]] platform::ImagePixels jacket_pixels() {
	constexpr int size = 192;
	juce::Image image(juce::Image::RGB, size, size, true);
	juce::Graphics g(image);
	g.fillAll(juce::Colour{0xffe6dfd0});
	g.setColour(juce::Colour{0xffbaa98b});
	g.fillEllipse(39, 155, 114, 12);
	juce::Path jacket;
	jacket.startNewSubPath(74, 29);
	for (const auto point : {juce::Point<float>{48, 40},
							 {17, 116},
							 {40, 129},
							 {60, 85},
							 {55, 154},
							 {137, 154},
							 {132, 85},
							 {152, 129},
							 {175, 116},
							 {144, 40},
							 {118, 29}})
		jacket.lineTo(point);
	jacket.closeSubPath();
	g.setColour(juce::Colour{0xff39618d});
	g.fillPath(jacket);
	g.setColour(juce::Colour{0xff234367});
	g.fillRect(74, 25, 44, 13);
	g.fillRect(63, 98, 23, 21);
	g.fillRect(106, 98, 23, 21);
	g.setColour(juce::Colour{0xff96c2ed});
	g.drawLine(96, 44, 96, 152, 2);
	g.drawLine(69, 30, 96, 53, 7);
	g.drawLine(123, 30, 96, 53, 7);
	for (int y = 62; y < 145; y += 17)
		g.fillEllipse(99.0f, static_cast<float>(y), 4.0f, 4.0f);
	platform::ImagePixels result{.width = size, .height = size};
	result.bytes.reserve(std::size_t{size} * size * 4);
	const juce::Image::BitmapData pixels(image,
										 juce::Image::BitmapData::readOnly);
	for (int y = 0; y < size; ++y)
		for (int x = 0; x < size; ++x) {
			const auto c = pixels.getPixelColour(x, y);
			result.bytes.insert(result.bytes.end(),
								{c.getRed(), c.getGreen(), c.getBlue(), 255});
		}
	return result;
}

[[nodiscard]] RootDestination destination(Page page) {
	using D = RootDestination;
	switch (page) {
		case Page::Catalog:
		case Page::Filters:
		case Page::Warning:
		case Page::Other:
			return D::Catalog;
		case Page::Add:
			return D::Add;
		case Page::More:
			return D::More;
		case Page::Settings:
		case Page::Quality:
		case Page::SettingsDiscard:
			return D::Settings;
		case Page::StorageFilters:
		case Page::Storages:
			return D::Storages;
		case Page::Storage:
			return D::StorageDetail;
		case Page::Item:
		case Page::WorkingPhotos:
			return D::ItemDetail;
		case Page::ItemForm:
		case Page::MissingName:
		case Page::MissingClass:
		case Page::MissingTag:
		case Page::InvalidDate:
		case Page::AmountError:
		case Page::CurrencyError:
		case Page::OptionalWarning:
		case Page::Discard:
		case Page::ClearTags:
		case Page::ClearDraft:
		case Page::EditItem:
		case Page::Pending:
		case Page::Listing:
		case Page::Finance:
			return D::ItemForm;
		case Page::EditStorage:
		case Page::ArchiveWarning:
		case Page::PendingStorage:
		case Page::StorageForm:
			return D::StorageForm;
		case Page::Viewer:
		case Page::PhotoUnavailable:
		case Page::DeletePhoto:
			return D::PhotoViewer;
		case Page::Backup:
		case Page::WorkingZip:
		case Page::Installing:
		case Page::Review:
		case Page::ReviewRisk:
		case Page::ReviewLocalRisk:
		case Page::ReviewLocal:
		case Page::History:
		case Page::HistoryEmpty:
		case Page::Damaged:
		case Page::IssueList:
		case Page::SafeMode:
			return D::BackupRecovery;
	}
	return D::Catalog;
}

class ExampleScreen final : public juce::Component {
public:
	ExampleScreen(localization::Localization& loc, const GuideStep& step)
		: localization(loc), chrome({}, loc) {
		setLookAndFeel(&theme);
		setOpaque(true);
		addAndMakeVisible(chrome);
		viewport.setViewedComponent(&content, false);
		viewport.setScrollBarsShown(true, false);
		viewport.setScrollBarThickness(4);
		addAndMakeVisible(viewport);
		create_catalog(step.page);
		configure_page(step);
	}

	~ExampleScreen() override {
		viewport.setViewedComponent(nullptr, false);
		setLookAndFeel(nullptr);
	}

	void paint(juce::Graphics& graphics) override {
		graphics.fillAll(background_colour());
	}

	GuideFrame draw(const GuideStep& step, juce::Rectangle<int> bounds,
					juce::Rectangle<int> safe, float scale) {
		setSize(bounds.getWidth(), bounds.getHeight());
		chrome.setBounds(getLocalBounds());
		ScreenRenderer renderer({session,
								 route,
								 filters,
								 item,
								 storage,
								 feedback,
								 backup,
								 display,
								 cache,
								 operation,
								 localization,
								 content,
								 editors,
								 {},
								 {}});
		const bool storages = route.destination == RootDestination::Storages;
		const auto draft_count =
			storages ? catalog::count_storage_matches(session.search_index, {},
													  filters.storage_draft)
					 : catalog::count_catalog_matches(
						   session.search_index, {}, filters.draft,
						   {.include_storage_results_for_empty_query = true});
		chrome.update_model(
			{.destination		= route.destination,
			 .item_form_mode	= item.mode,
			 .storage_form_mode = storage.mode,
			 .title				= renderer.screen_title(),
			 .catalog_draft_result_count =
				 juce_text(localization.result_count(draft_count)),
			 .session_fatal			 = session.fatal(),
			 .shell_operation_active = operation.active(),
			 .catalog_filters_active =
				 step.target == GuideTarget::ResetSearch
				 || step.target == GuideTarget::AppliedFilters,
			 .catalog_filter_panel_visible = filters.panel_visible,
			 .reviewing_discard			   = route.reviewing_discard,
			 .save_warning				   = feedback.edit_warning,
			 .form_confirmation =
				 item.confirm_clear_tags || item.photo_deck.confirming_clear
				 || display.pending_delete_photo_id.has_value(),
			 .reviewing_backup = backup.detail_open()});
		auto area = chrome.layout_shell(safe);
		if (operation.active()) {
			auto& banner = progress.emplace(std::function<void()>{});
			addAndMakeVisible(banner);
			banner.setBounds(area.removeFromTop(
				ShellOperationProgressComponent::preferred_height));
			banner.update_model(
				operation_progress_model(operation, localization));
			area.removeFromTop(6);
		}
		viewport.setBounds(area);
		content.set_viewport_height_hint(viewport.getHeight());
		content.setSize(viewport.getWidth(), 1);
		content.begin_rebuild();
		renderer.build_screen();
		content.end_rebuild();
		auto target = reveal_guide_target(chrome, viewport, step.target);
		if (progress)
			if (auto* control = find_guide_target(*progress, step.target))
				target = getLocalArea(control, control->getLocalBounds());
		return {createComponentSnapshot(getLocalBounds(), true, scale), target};
	}

private:
	void create_catalog(Page page) {
		const auto text = [this](Message id) { return localization.text(id); };
		session.paths	= platform::AppPrivatePaths{};
		session.source	= CatalogSessionStartupSource::ExistingCatalog;
		session.load_status = persistence::CatalogLoadStatus::Normal;
		if (page == Page::Damaged || page == Page::Warning
			|| page == Page::IssueList) {
			backup.report.expanded = page == Page::IssueList;
			session.load_status = persistence::CatalogLoadStatus::Degraded;
			session.startup_diagnostics.push_back(
				{.code	  = "photo_missing",
				 .message = text(Message::ViewerUnavailable)});
		} else if (page == Page::SafeMode) {
			session.source = CatalogSessionStartupSource::StartupCrashSafeMode;
			session.load_status = persistence::CatalogLoadStatus::Fatal;
		}
		// One item, one parent and a child storage are enough to illustrate
		// paths, moving records, search, sales, archiving and recovery counts.
		item.draft = {
			.display_name = text(Message::GuideSampleItem),
			.category	  = text(Message::GuideSampleCategory),
			.storage_id	  = wardrobe,
			.tags		  = {{text(Message::GuideSampleKey),
							  text(Message::GuideSampleBlue)}},
			.notes		  = text(Message::GuideSampleNote),
			.status		  = domain::ItemStatus::Listed,
			.listing = {.marketplace = text(Message::GuideSampleMarketplace),
						.url		 = "https://example.org/items/jacket",
						.listed_on	 = domain::BusinessDate{"2026-03-15"},
						.price		 = domain::MoneyAmount{85, 0, "USD"}},
			.acquisition = {.source		 = text(Message::GuideSampleShop),
							.acquired_on = domain::BusinessDate{"2025-11-03"},
							.cost		 = domain::MoneyAmount{30, 0, "USD"}},
			.finance = {.original_price	 = domain::MoneyAmount{120, 0, "USD"},
						.real_sale_price = domain::MoneyAmount{75, 0, "USD"},
						.expenses_total	 = domain::MoneyAmount{5, 0, "USD"}}};
		storage.draft = {.display_name		= text(Message::GuideSampleStorage),
						 .storage_type		= text(Message::GuideSampleType),
						 .parent_storage_id = home,
						 .location = text(Message::GuideSampleLocation)};
		const auto& d = item.draft;
		const auto& s = storage.draft;
		catalog::CatalogRepositoryInput input{
			.items = {{.record = {.id			= jacket,
								  .display_name = d.display_name,
								  .category		= d.category,
								  .storage_id	= wardrobe,
								  .tags			= d.tags,
								  .notes		= d.notes,
								  .status		= d.status,
								  .listing		= d.listing}}},
			.storages =
				{{.record = {.id		   = home,
							 .display_name = text(Message::GuideSampleHome),
							 .storage_type = text(Message::GuideSampleHome)}},
				 {.record = {.id				= wardrobe,
							 .display_name		= s.display_name,
							 .storage_type		= s.storage_type,
							 .parent_storage_id = home,
							 .location			= s.location}}},
			.photos =
				{{.record = {.id = front, .owner_id = jacket, .is_main = true}},
				 {.record = {.id			   = detail,
							 .owner_id		   = jacket,
							 .sort_order	   = 1,
							 .width			   = 192,
							 .height		   = 192,
							 .encoded_bytes	   = 32000,
							 .source_mime_type = "image/jpeg"}}},
			.media = {.readable_photo_media_files = {
						  "media/photos/guide-front.jxl",
						  "media/photos/guide-detail.jxl"}}};
		if (page == Page::Damaged || page == Page::Warning
			|| page == Page::IssueList)
			input.media.readable_photo_media_files.pop_back();
		session.repository =
			catalog::build_catalog_repository(std::move(input));
		session.search_index = catalog::build_search_index(session.repository);
	}

	void configure_page(const GuideStep& step) {
		const auto page			  = step.page;
		if (page == Page::WorkingPhotos || page == Page::WorkingZip
			|| page == Page::Installing) {
			const bool photos		  = page == Page::WorkingPhotos;
			const bool saving		  = page == Page::Installing;
			using Job				  = ShellOperationJobType;
			using Phase				  = platform::ProgressMessageId;
			operation.state			  = ShellOperationState::Running;
			operation.job_type		  = photos	 ? Job::DirectImport
										: saving ? Job::BackupImportReplacement
												 : Job::BackupExport;
			operation.latest_progress = OperationProgress{
				.event = {.operation_id =
							  core::OperationIdentifier::try_create_file_safe(
								  "guide-progress")
								  .value(),
						  .message_id =
							  photos   ? Phase::JpegXlEncodeStarted
							  : saving ? Phase::CatalogReplacementMovingStaged
									   : Phase::Copying,
						  .current_units = 3750,
						  .total_units	 = 10000,
						  .cancellable	 = !saving}};
			if (photos)
				operation.latest_progress->photo = PhotoBatchPosition{3, 5};
		}
		route.destination		  = destination(page);
		route.reviewing_discard =
			page == Page::Discard || page == Page::SettingsDiscard;
		if (route.destination == RootDestination::Settings)
			editors.load_settings(session.settings);
		route.selected_item_id	  = jacket;
		route.selected_storage_id = wardrobe;
		filters.panel_visible =
			page == Page::Filters || page == Page::StorageFilters;
		if (page == Page::StorageFilters) {
			filters.storage_draft.storage_types = {storage.draft.storage_type};
			filters.storage_draft.parent_storage_id = home;
		}
		if (step.target == GuideTarget::AppliedFilters) {
			filters.applied.categories = {item.draft.category};
			filters.applied.statuses   = {domain::ItemStatus::Listed};
			filters.storage_filters.storage_types = {
				storage.draft.storage_type};
			filters.storage_filters.parent_storage_id = home;
			filters.storage_filters.photo_presence =
				catalog::SearchPhotoPresenceFilter::NoPhotos;
		}
		if (step.target == GuideTarget::ResetSearch) {
			filters.applied.photo_presence =
				catalog::SearchPhotoPresenceFilter::BrokenPhotos;
			filters.storage_filters.photo_presence =
				catalog::SearchPhotoPresenceFilter::BrokenPhotos;
		}
		const bool local_review =
			page == Page::ReviewLocal || page == Page::ReviewLocalRisk;
		if (page == Page::History || page == Page::HistoryEmpty
			|| local_review) {
			auto& history = backup.history.emplace();
			if (page != Page::HistoryEmpty)
				history.copies.push_back(
					{.saved_at = core::EpochMilliseconds{1'735'732'800'000}});
			if (local_review)
				history.selection = 0;
		}
		if (page == Page::Review || page == Page::ReviewRisk || local_review) {
			auto& stage		 = backup.pending_import_staging.emplace();
			if (!local_review) {
				stage.source_name		 = "shuba-backup.zip";
				stage.archive_byte_count = 3720000;
			}
			stage.category	 = core::OperationResultCategory::Success;
			stage.validation = {
				.load_status	   = persistence::CatalogLoadStatus::Normal,
				.items_accepted	   = 1,
				.storages_accepted = 2,
				.photos_accepted   = 2};
			if (page == Page::ReviewRisk || page == Page::ReviewLocalRisk) {
				stage.validation.load_status =
					persistence::CatalogLoadStatus::Degraded;
				stage.validation.items_skipped = 1;
			}
		}
		if (page == Page::Catalog || page == Page::Warning || page == Page::Item
			|| page == Page::WorkingPhotos || page == Page::Storage) {
			const auto pixels = jacket_pixels();
			cache.put(make_internal_photo_preview_identity(front, {96, 96}),
					  pixels);
			cache.put(make_internal_photo_preview_identity(front,
														   detail_preview_size),
					  pixels);
		}
		if (route.destination == RootDestination::ItemForm) {
			const bool pending =
				page == Page::Pending || page == Page::ClearDraft;
			const bool new_item =
				page == Page::ItemForm || page == Page::MissingName
				|| page == Page::MissingClass || page == Page::OptionalWarning;
			if (!new_item && !pending) {
				item.draft.existing_id = jacket;
				item.mode			   = FormMode::Edit;
				cache.put(make_internal_photo_preview_identity(
							  front, detail_preview_size),
						  jacket_pixels());
			} else {
				item.draft.status = domain::ItemStatus::Draft;
				item.draft.tags.clear();
				item.draft.notes.clear();
				item.draft.listing	   = {};
				item.draft.acquisition = {};
				item.draft.finance	   = {};
			}
			if (page == Page::ClearTags
				|| step.target == GuideTarget::ClearTags) {
				item.draft.tags.push_back(
					{localization.text(Message::GuideSampleSize), "M"});
				item.confirm_clear_tags = page == Page::ClearTags;
			}
			if (pending) {
				item.photo_deck.confirming_clear = page == Page::ClearDraft;
				item.pending_photos.push_back(
					{.display_name	= "jacket.jpg",
					 .byte_count	= 172400,
					 .status		= PendingPhotoStatus::Staged,
					 .staged_source = platform::ContentSourceDescriptor{},
					 .staged_path	= "guide-jacket.jpg"});
				item.pending_photos.push_back(
					{.source_index	= 1,
					 .display_name	= "detail.jpg",
					 .byte_count	= 83045,
					 .status		= PendingPhotoStatus::Staged,
					 .staged_source = platform::ContentSourceDescriptor{},
					 .staged_path	= "guide-detail.jpg"});
				item.photo_deck.staged_selected = true;
				feedback.photo_message =
					localization.pending_photo_staging_completed(
						{.staged_count = item.pending_photos.size()});
				cache.put(make_staged_photo_preview_identity(
							  item.pending_photos.front(), detail_preview_size),
						  jacket_pixels());
			}
			if (page == Page::Finance)
				item.draft.status = domain::ItemStatus::Sold;
			if (page == Page::MissingName) {
				item.draft.display_name.clear();
				item.errors.name = true;
			} else if (page == Page::MissingClass) {
				item.draft.category.clear();
				item.errors.classification = true;
			} else if (page == Page::MissingTag) {
				item.draft.tags = {
					{"", localization.text(Message::GuideSampleBlue)}};
				item.errors.tag = 0;
			} else if (page == Page::OptionalWarning) {
				item.draft.storage_id.reset();
				feedback.edit_warning = true;
				feedback.edit_message =
					localization.text(Message::FormsMissingStorageAndPhoto);
			}
			item.listing_expanded =
				page == Page::Listing || page == Page::InvalidDate
				|| page == Page::AmountError || page == Page::CurrencyError;
			item.finance_expanded = page == Page::Finance;
			editors.load_item(item.draft);
			if (step.target == GuideTarget::CurrencyShortcut)
				editors.listing_price.load({"85", {}});
			if (page == Page::InvalidDate || page == Page::AmountError
				|| page == Page::CurrencyError) {
				if (page == Page::InvalidDate)
					editors.listed_on.setText("2026-02-30",
											  juce::dontSendNotification);
				if (page == Page::AmountError)
					editors.listing_price.amount.setText(
						"85.0.5", juce::dontSendNotification);
				if (page == Page::CurrencyError)
					editors.listing_price.currency.setText(
						{}, juce::dontSendNotification);
				item.finance_error = apply_item_finance_fields(
					editors.finance_fields(), item.draft);
			}
		}
		if (route.destination == RootDestination::StorageForm) {
			if (page == Page::EditStorage || page == Page::ArchiveWarning) {
				storage.draft.existing_id = wardrobe;
				storage.mode			  = FormMode::Edit;
			}
			if (page == Page::ArchiveWarning) {
				storage.draft.lifecycle_status =
					domain::StorageLifecycleStatus::Archived;
				feedback.edit_warning = true;
				feedback.edit_message =
					localization.text(Message::FormsArchiveWithContents);
			}
			editors.load_storage(storage.draft);
		}
		if (route.destination == RootDestination::PhotoViewer) {
			route.selected_photo_owner = domain::PhotoOwner{.id = jacket};
			route.selected_photo_id	   = detail;
			display.displayed_photo_id = detail;
			display.result			   = {
							.status	  = catalog::PhotoDisplayStatus::Decoded,
							.category = core::OperationResultCategory::Success,
							.pixels	  = jacket_pixels()};
			if (page == Page::DeletePhoto)
				display.pending_delete_photo_id = detail;
			if (page == Page::PhotoUnavailable)
				display.result = {};
		}
	}

	localization::Localization& localization;
	Theme theme;
	const core::StableIdentifier jacket	  = sample_id("guide-jacket");
	const core::StableIdentifier wardrobe = sample_id("guide-wardrobe");
	const core::StableIdentifier home	  = sample_id("guide-home");
	const core::StableIdentifier front	  = sample_id("guide-front");
	const core::StableIdentifier detail	  = sample_id("guide-detail");
	CatalogSessionState session;
	RouteState route;
	CatalogFilterState filters;
	ItemFormState item;
	StorageFormState storage;
	FeedbackState feedback;
	BackupState backup;
	PhotoDisplayState display;
	ImagePreviewCache cache;
	OperationState operation;
	std::optional<ShellOperationProgressComponent> progress;
	FormEditors editors;
	ChromeComponent chrome;
	ContentComponent content;
	juce::Viewport viewport;
};
}	 // namespace

juce::Rectangle<int> reveal_guide_target(ChromeComponent& chrome,
										 juce::Viewport& viewport,
										 GuideTarget target) {
	if (auto* control = find_guide_target(chrome, target))
		return chrome.getLocalArea(control, control->getLocalBounds())
			.translated(chrome.getX(), chrome.getY());
	auto* content = viewport.getViewedComponent();
	if (!content)
		return {};
	auto* control = find_guide_target(*content, target);
	if (!control)
		return {};
	const auto row = content->getLocalArea(control, control->getLocalBounds());
	const auto window = viewport.getViewArea();
	if (!window.contains(row)) {
		viewport.setViewPosition(0, std::max(0, row.getY() - 10));
	} else {
		// If a tall target is centred on a short screen, move it toward
		// the nearer edge before resorting to scrolling the instructions.
		const int above = row.getY() - window.getY();
		const int below = window.getBottom() - row.getBottom();
		if (std::max(above, below) < 198) {
			const int towards_top =
				std::min(above - 6, content->getHeight() - window.getBottom());
			const int towards_bottom = std::min(below - 6, window.getY());
			if (below + towards_top > above + towards_bottom && towards_top > 0)
				viewport.setViewPosition(0, window.getY() + towards_top);
			else if (towards_bottom > 0)
				viewport.setViewPosition(0, window.getY() - towards_bottom);
		}
	}
	const auto visible =
		viewport.getLocalArea(control, control->getLocalBounds())
			.getIntersection(viewport.getLocalBounds());
	return visible.translated(viewport.getX(), viewport.getY());
}

GuideFrame make_guide_example(const GuideStep& step,
							  localization::Localization& localization,
							  juce::Rectangle<int> bounds,
							  juce::Rectangle<int> safe, float scale) {
	if (bounds.isEmpty() || safe.isEmpty())
		return {};
	ExampleScreen sample(localization, step);
	return sample.draw(step, bounds, safe, std::clamp(scale, 1.0f, 2.0f));
}
}	 // namespace shuba::ui
