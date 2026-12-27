#pragma once

#include "Platform/PlatformServices.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>

namespace shuba::platform {
// A short-lived adapter for one worker-side transfer. Stream callbacks borrow
// the open handles for the duration of a call and run on the calling thread.
struct ContentTransfer final {
	struct Input final {
		std::optional<std::uint64_t> size;
		// 0 means EOF. An absent value indicates a read error.
		std::function<std::optional<std::size_t>(std::span<char>)> read;
	};
	struct Output final {
		std::function<bool(std::span<const char>)> write;
		std::function<bool()> finish;
	};

	const PlatformOperationContext& context;
	ProgressSink& progress;
	CancellationToken& cancellation;

	[[nodiscard]] PlatformValueResult<StagedContent> stage_local(
		const ContentStagingRequest& request) const;
	[[nodiscard]] PlatformValueResult<StagedContent> stage(
		const ContentStagingRequest& request, const Input& input,
		std::string display_name) const;
	[[nodiscard]] core::OperationResult export_local(
		const DocumentCopyRequest& request) const;
	[[nodiscard]] core::OperationResult export_document(
		const Input& input, const Output& output) const;

private:
	[[nodiscard]] PlatformValueResult<std::uint64_t> copy(
		const Input& input, const Output& output,
		core::OperationResultCategory failure) const;
};
}	 // namespace shuba::platform
