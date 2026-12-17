//
// Created by leoul on 2026-11-03.
//

#ifndef NETWORLD_NETBATCH_H
#define NETWORLD_NETBATCH_H

#pragma once
#include <cstdint>
#include <vector>

/**
 * @brief Contiguous Structure-of-Arrays (SoA) column holding one replicated component type for a batch of entities.
 */
struct NetColumn {
    uint16_t net_id = 0;         ///< Registered network component ID.
    uint16_t element_size = 0;   ///< Size in bytes of a single component instance.
    std::vector<uint8_t> payload; ///< Raw component data (size = entities.size() * element_size).
};

/**
 * @brief Replicated archetype snapshot pairing a list of entity IDs with their SoA component columns.
 */
struct NetBatch {
    std::vector<uint64_t> entities;
    std::vector<NetColumn> columns;
};

#endif //NETWORLD_NETBATCH_H
