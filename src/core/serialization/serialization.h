//
// Created by leoul on 2026-11-02.
//

#ifndef NETWORLD_SERIALIZATION_H
#define NETWORLD_SERIALIZATION_H
#pragma once
#include <vector>
#include <cstdint>
#include "NetBatch.h"

/**
 * @brief Serializes a NetBatch (entity IDs + SoA component columns) into a binary block.
 * @param batch Replicated archetype batch to encode.
 * @return Encoded byte vector, or empty if the batch contains no entities.
 */
std::vector<uint8_t> serialize_batch(const NetBatch& batch);

#endif //NETWORLD_SERIALIZATION_H
