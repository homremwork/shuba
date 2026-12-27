#pragma once

#include "Persistence/MetadataSchema.hpp"
#include "Platform/PlatformServices.hpp"
#include "UI/AppShell/FormEditors.hpp"
#include "UI/AppShell/OperationRunner.hpp"
#include "UI/AppShell/State.hpp"
#include "UI/Session/CatalogSessionState.hpp"
#include "UI/Session/EntityEditTypes.hpp"
#include "UI/Session/PhotoSessionTypes.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstddef>
#include <filesystem>
#include <functional>
#include <optional>
#include <string_view>
#include <vector>

namespace shuba::localization {
class Localization;
}

namespace shuba::ui {
class EditCoordinator final {
public:
	struct Dependencies final {
		CatalogSessionState& session;
		RouteState& route;
		ItemFormState& item_form;
		StorageFormState& storage_form;
		FeedbackState& feedback;
		core::IdentifierSource& identifiers;
		core::Clock& clock;
		core::OperationGate& operation_gate;
		platform::ContentStagingService& content_staging_service;
		platform::SourceByteFingerprintService& source_fingerprint_service;
		platform::SourceImageDecodeService& source_decode_service;
		platform::InternalPhotoCodec& internal_photo_codec;
		OperationRunner& shell_operation_runner;
		OperationState& shell_operation_state;
		localization::Localization& localization;
		FormEditors& editors;
		std::function<void()> cleanup_item_pending_photos;
		std::function<void()> cleanup_storage_pending_photos;
		std::function<void(const std::filesystem::path&)>
			invalidate_staged_photo_preview;
		std::function<void()> refresh_all;
		std::function<void()> refresh_content;
		std::function<void(ShellOperationJobType, std::uint64_t)>
			begin_shell_operation;
		std::function<void()> complete_shell_operation;
	};

	explicit EditCoordinator(Dependencies dependencies);

	void open_new_item_form(std::optional<core::StableIdentifier> storage_id);
	void open_existing_item_form(core::StableIdentifier item_id);
	void open_new_storage_form(std::optional<core::StableIdentifier> parent_id);
	void open_existing_storage_form(core::StableIdentifier storage_id);
	[[nodiscard]] bool has_unsaved_changes() const;
	void set_item_pending_photo_as_main(std::size_t pending_photo_index);
	void set_storage_pending_photo_as_main(std::size_t pending_photo_index);
	void refresh_save_warning();
	void save_item_form();
	void save_storage_form();

private:
	void apply_entity_edit_result(EntityEditResult result);
	bool validate_required_fields(FormErrors& errors, std::string_view name,
								  std::string_view classification,
								  const std::vector<domain::TagRow>& tags,
								  juce::TextEditor& name_editor,
								  juce::TextEditor& classification_editor);
	void set_pending_photo_as_main(
		ManagedPhotoDeckState& photo_deck,
		std::vector<PendingPhotoSource>& pending_photos,
		std::size_t pending_photo_index);
	void reset_item_form();
	void reset_storage_form();
	void load_item_form_from_record(const persistence::ItemEnvelope& item);
	void load_storage_form_from_record(
		const persistence::StorageEnvelope& storage);
	[[nodiscard]] bool report_save_issue(const EntityEditResult& result);
	template<typename Form, typename SaveResult>
	void apply_pending_save(Form& form, SaveResult result);

	CatalogSessionState& session;
	RouteState& route;
	ItemFormState& item_form;
	StorageFormState& storage_form;
	FeedbackState& feedback;
	core::IdentifierSource& identifiers;
	core::Clock& clock;
	core::OperationGate& operation_gate;
	platform::ContentStagingService& content_staging_service;
	platform::SourceByteFingerprintService& source_fingerprint_service;
	platform::SourceImageDecodeService& source_decode_service;
	platform::InternalPhotoCodec& internal_photo_codec;
	OperationRunner& shell_operation_runner;
	OperationState& shell_operation_state;
	localization::Localization& localization;
	FormEditors& editors;
	std::function<void()> cleanup_item_pending_photos_handler;
	std::function<void()> cleanup_storage_pending_photos_handler;
	std::function<void(const std::filesystem::path&)>
		invalidate_staged_photo_preview_handler;
	std::function<void()> refresh_all_handler;
	std::function<void()> refresh_content_handler;
	std::function<void(ShellOperationJobType, std::uint64_t)>
		begin_shell_operation_handler;
	std::function<void()> complete_shell_operation_handler;
};
}	 // namespace shuba::ui
