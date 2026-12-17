//
// Created by leoul on 2026-11-14.
//

#ifndef NETWORLD_NETSTREAM_H
#define NETWORLD_NETSTREAM_H
#include <concepts>
#include <optional>
#include <type_traits>

namespace networld {
    /** @brief Concept matching any integral type except bool. */
    template <typename T>
    concept NetIntegral = std::integral<T> && !std::same_as<T, bool>;

    /** @brief Concept matching any enumeration type. */
    template <typename T>
    concept NetEnum = std::is_enum_v<T>;

    /** @brief Concept matching types that provide a static `std::optional<T> deserialize(Reader&)` method. */
    template<typename T, typename Reader>
    concept NetReadable = requires(Reader& r)
    {
        { T::deserialize(r) } -> std::same_as<std::optional<T>>;
    };

    /** @brief Concept matching types that provide a `void serialize(Writer&) const` method. */
    template<typename T, typename Writer>
    concept NetWritable = requires(const T& obj, Writer& w)
    {
        { obj.serialize(w) } -> std::same_as<void>;
    };

    /** @brief Concept matching types that are both writable and readable with the given stream types. */
    template <typename T, typename Reader, typename Writer>
    concept NetSerializable = NetWritable<T, Writer> && NetReadable<T, Reader>;

} // namespace networld

#endif //NETWORLD_NETSTREAM_H
