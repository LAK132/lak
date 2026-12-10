#include "lak/string_view.hpp"
#include "lak/unicode.hpp"

template<typename TO, typename FROM>
inline void lak::strconv(lak::string<TO> &dst, const lak::string<FROM> &src)
{
	if constexpr (lak::is_same_v<TO, FROM>)
		dst += src;
	else
		for (const auto &[c, len] : lak::codepoint_range(src))
			lak::append_codepoint(dst, c);
}

template<typename TO, typename FROM>
inline lak::string<TO> lak::strconv(const lak::string<FROM> &str)
{
	lak::string<TO> result;
	lak::strconv(result, str);
	return result;
}

template<typename FROM>
inline lak::astring lak::to_astring(const lak::string<FROM> &str)
{
	return lak::strconv<char>(str);
}

template<typename FROM>
inline lak::astring lak::to_utf8_astring(const lak::string<FROM> &str)
{
	lak::astring dst;
	if constexpr (lak::is_same_v<char, FROM>)
		dst += str;
	else
		for (const auto &[c, len] : lak::codepoint_range(str))
			lak::append_codepoint_utf8(dst, c);
	return dst;
}

template<typename FROM>
inline lak::wstring lak::to_wstring(const lak::string<FROM> &str)
{
	return lak::strconv<wchar_t>(str);
}

template<typename FROM>
inline lak::u8string lak::to_u8string(const lak::string<FROM> &str)
{
	return lak::strconv<char8_t>(str);
}

template<typename FROM>
inline lak::u16string lak::to_u16string(const lak::string<FROM> &str)
{
	return lak::strconv<char16_t>(str);
}

template<typename FROM>
inline lak::u32string lak::to_u32string(const lak::string<FROM> &str)
{
	return lak::strconv<char32_t>(str);
}

template<typename TO, typename FROM>
inline void lak::strconv(lak::string<TO> &dst, lak::string_view<FROM> src)
{
	if constexpr (lak::is_same_v<TO, FROM>)
		dst += src;
	else
		for (const auto &[c, len] : lak::codepoint_range(src))
			lak::append_codepoint(dst, c);
}

template<typename TO, typename FROM>
inline lak::string<TO> lak::strconv(lak::string_view<FROM> str)
{
	lak::string<TO> result;
	lak::strconv(result, str);
	return result;
}

template<typename FROM>
inline lak::astring lak::to_astring(lak::string_view<FROM> str)
{
	return lak::strconv<char>(str);
}

template<typename FROM>
inline lak::astring lak::to_utf8_astring(lak::string_view<FROM> str)
{
	lak::astring dst;
	if constexpr (lak::is_same_v<char, FROM>)
		dst += str;
	else
		for (const auto &[c, len] : lak::codepoint_range(str))
			lak::append_codepoint_utf8(dst, c);
	return dst;
}

template<typename FROM>
inline lak::wstring lak::to_wstring(lak::string_view<FROM> str)
{
	return lak::strconv<wchar_t>(str);
}

template<typename FROM>
inline lak::u8string lak::to_u8string(lak::string_view<FROM> str)
{
	return lak::strconv<char8_t>(str);
}

template<typename FROM>
inline lak::u16string lak::to_u16string(lak::string_view<FROM> str)
{
	return lak::strconv<char16_t>(str);
}

template<typename FROM>
inline lak::u32string lak::to_u32string(lak::string_view<FROM> str)
{
	return lak::strconv<char32_t>(str);
}

template<typename FROM>
inline lak::astring lak::to_astring(const FROM *str, size_t max_length)
{
	return lak::strconv<char>(
	  lak::string_view<FROM>::from_c_str(str, max_length));
}

template<typename FROM>
inline lak::astring lak::to_utf8_astring(const FROM *str, size_t max_length)
{
	return lak::to_utf8_astring(
	  lak::string_view<FROM>::from_c_str(str, max_length));
}

template<typename FROM>
inline lak::wstring lak::to_wstring(const FROM *str, size_t max_length)
{
	return lak::strconv<wchar_t>(
	  lak::string_view<FROM>::from_c_str(str, max_length));
}

template<typename FROM>
inline lak::u8string lak::to_u8string(const FROM *str, size_t max_length)
{
	return lak::strconv<char8_t>(
	  lak::string_view<FROM>::from_c_str(str, max_length));
}

template<typename FROM>
inline lak::u16string lak::to_u16string(const FROM *str, size_t max_length)
{
	return lak::strconv<char16_t>(
	  lak::string_view<FROM>::from_c_str(str, max_length));
}

template<typename FROM>
inline lak::u32string lak::to_u32string(const FROM *str, size_t max_length)
{
	return lak::strconv<char32_t>(
	  lak::string_view<FROM>::from_c_str(str, max_length));
}

LAK_EXTERN_TEMPLATE_FOREACH_CHAR(lak::codepoint_iterator)
LAK_EXTERN_TEMPLATE_FOREACH_CHAR(lak::codepoint_range)
