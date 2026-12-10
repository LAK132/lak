// This library assumes that char only holds 7bit ASCII characters, and that
// wchar_t will hold Unicode characters. wchar_t encoding is determined based
// on its size.

#include "lak/span.hpp"
#include "lak/tuple.hpp"

#ifndef LAK_UNICODE_HPP
#	define LAK_UNICODE_HPP

#	include "lak/string.hpp"

namespace lak
{
	// The length of the character length (not codepoint length) of the string if
	// it was converted to TO type characters.
	template<typename TO, typename FROM>
	size_t converted_string_length(lak::string_view<FROM> str);
	template<typename TO>
	size_t converted_utf8_string_length(lak::string_view<char> str);

	// Returns the length of the multi-byte first/offset character (always 1 for
	// non-multi-byte string types). Returns 0 if character has a bad encoding
	// or the string is empty.
	uint8_t character_length(lak::string_view<char> str);
	uint8_t utf8_character_length(lak::string_view<char> str);
	uint8_t character_length(lak::string_view<wchar_t> str);
	uint8_t character_length(lak::string_view<char8_t> str);
	uint8_t character_length(lak::string_view<char16_t> str);
	uint8_t character_length(lak::string_view<char32_t> str);
	template<typename CHAR>
	uint8_t character_length(const lak::string<CHAR> &str, size_t offset);

	// Returns the Unicode character code representing the first/offset
	// character. Returns NUL on error (use character_length to get more
	// information).
	char32_t codepoint(lak::string_view<char> str);
	char32_t utf8_codepoint(lak::string_view<char> str);
	char32_t codepoint(lak::string_view<wchar_t> str);
	char32_t codepoint(lak::string_view<char8_t> str);
	char32_t codepoint(lak::string_view<char16_t> str);
	char32_t codepoint(lak::string_view<char32_t> str);
	template<typename CHAR>
	char32_t codepoint(const lak::string<CHAR> &str, size_t offset);

	template<typename CHAR>
	using codepoint_buffer_t      = CHAR[lak::chars_per_codepoint_v<CHAR>];
	using codepoint_buffer_utf8_t = char[lak::chars_per_codepoint_v<char8_t>];

	template<typename CHAR>
	using codepoint_buffer_span =
	  lak::span<CHAR, lak::chars_per_codepoint_v<CHAR>>;
	using codepoint_buffer_span_utf8_char =
	  lak::span<char, lak::chars_per_codepoint_v<char8_t>>;

	template<typename CHAR,
	         size_t SIZE,
	         lak::enable_if_i<(SIZE >= lak::chars_per_codepoint_v<CHAR>)> = 0>
	force_inline constexpr lak::codepoint_buffer_span<CHAR> codepoint_buffer(
	  lak::span<CHAR, SIZE> buf)
	{
		return buf.template first<lak::chars_per_codepoint_v<CHAR>>();
	}
	template<size_t SIZE,
	         lak::enable_if_i<(SIZE >= lak::chars_per_codepoint_v<char8_t>)> = 0>
	force_inline constexpr lak::codepoint_buffer_span_utf8_char
	utf8_codepoint_buffer(lak::span<char, SIZE> buf)
	{
		return buf.template first<lak::chars_per_codepoint_v<char8_t>>();
	}

	template<typename CHAR>
	uint8_t codepoint_length(char32_t code);

	lak::span<char> from_codepoint(lak::codepoint_buffer_span<char> buffer,
	                               char32_t code);
	lak::span<char> from_codepoint(lak::codepoint_buffer_span_utf8_char buffer,
	                               char32_t code);
	lak::span<wchar_t> from_codepoint(lak::codepoint_buffer_span<wchar_t> buffer,
	                                  char32_t code);
	lak::span<char8_t> from_codepoint(lak::codepoint_buffer_span<char8_t> buffer,
	                                  char32_t code);
	lak::span<char16_t> from_codepoint(
	  lak::codepoint_buffer_span<char16_t> buffer, char32_t code);
	lak::span<char32_t> from_codepoint(
	  lak::codepoint_buffer_span<char32_t> buffer, char32_t code);

	template<typename CHAR>
	void append_codepoint(lak::string<CHAR> &str, char32_t code);
	void append_codepoint_utf8(lak::string<char> &str, char32_t code);

	template<typename CHAR>
	struct codepoint_iterator
	{
	private:
		lak::string_view<CHAR> _data;
		lak::pair<char32_t, uint8_t> _current;

	public:
		struct sentinel
		{
		};

		inline constexpr codepoint_iterator(lak::string_view<CHAR> str) noexcept
		: _data(str)
		{
			operator++();
		}

		inline constexpr const lak::pair<char32_t, uint8_t> &operator*()
		  const noexcept;

		inline constexpr codepoint_iterator &operator++() noexcept;

		inline constexpr bool operator==(sentinel) const noexcept;

		inline constexpr bool operator!=(sentinel) const noexcept;
	};

	template<typename CHAR>
	struct codepoint_range
	{
	private:
		lak::string_view<CHAR> _data;

	public:
		inline constexpr codepoint_range(lak::string_view<CHAR> str) noexcept
		: _data(str)
		{
		}

		inline constexpr codepoint_range(const lak::string<CHAR> &str) noexcept
		: _data(lak::string_view(str.c_str(), str.size()))
		{
		}

		inline constexpr codepoint_iterator<CHAR> begin() const noexcept;

		inline constexpr typename codepoint_iterator<CHAR>::sentinel end()
		  const noexcept;
	};

	template<typename TO, typename FROM>
	inline void foreach_char(lak::string_view<FROM> str, auto &&func);
	template<typename FROM>
	inline void foreach_achar(lak::string_view<FROM> str, auto &&func);
	template<typename FROM>
	inline void foreach_utf8_achar(lak::string_view<FROM> str, auto &&func);
	template<typename FROM>
	inline void foreach_wchar(lak::string_view<FROM> str, auto &&func);
	template<typename FROM>
	inline void foreach_u8char(lak::string_view<FROM> str, auto &&func);
	template<typename FROM>
	inline void foreach_u16char(lak::string_view<FROM> str, auto &&func);
	template<typename FROM>
	inline void foreach_u32char(lak::string_view<FROM> str, auto &&func);
}

#	include "lak/unicode.inl"

#endif