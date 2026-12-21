#include "global.h"
#include "atlas_relations.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    enum { N = ATLAS_RELATIONS_CAPACITY };
    struct AtlasRelations table = {0};
    _Static_assert(N >= 3, "Tests need three participants");
    assert(!AtlasRelations_Write(&table, 0, 0));
    assert(!AtlasRelations_Write(&table, N, 0));
    assert(!AtlasRelations_Find(&table, 0, ~0u));
    assert(!AtlasRelations_Read(&table, 1, N)->wary);
    AtlasRelations_Write(&table, 0, 1)->calm = FAMILIAR;
    assert(AtlasRelations_Find(&table, 0, 1)->calm == FAMILIAR);
    assert(!AtlasRelations_Read(&table, 1, 0)->calm);
    AtlasRelations_Write(&table, 1, 0)->wary = MEMORY_TURNS;
    AtlasRelations_Write(&table, 2, 0)->calm = 3;
    AtlasRelations_Forget(&table, 1);
    assert(!AtlasRelations_Read(&table, 1, 0)->wary);
    assert(!AtlasRelations_Read(&table, 0, 1)->calm);
    assert(AtlasRelations_Read(&table, 2, 0)->calm == 3);
    AtlasRelations_Reset(&table);
    assert(!AtlasRelations_Read(&table, 2, 0)->calm);

#if ATLAS_RELATIONS_CAPACITY <= ATLAS_RELATIONS_DENSE_LIMIT
    assert(sizeof(table) == 4*N*N);
    for (unsigned i = 0; i < N; i++)
        for (unsigned j = 0; j < N; j++)
            if (i != j) assert(AtlasRelations_Write(&table, i, j) == &table.dense[i][j]);
#else
    assert(sizeof(table) <= 32*N);
    // Incoming warnings and established friends outlive weak sightings.
    for (unsigned j = 1; j <= ATLAS_RELATIONS_PEERS; j++)
        AtlasRelations_Write(&table, 0, j)->calm = FAMILIAR;
    *AtlasRelations_Write(&table, 0, 1) = (struct Relation){.wary = 1};
    AtlasRelations_Write(&table, 0, 2)->calm = 1;
    AtlasRelations_Write(&table, 0, 3)->away = 60;
    AtlasRelations_Write(&table, 0, 7)->calm = FAMILIAR;
    assert(!AtlasRelations_Find(&table, 0, 2));
    assert(AtlasRelations_Read(&table, 0, 1)->wary == 1);
    assert(AtlasRelations_Read(&table, 0, 3)->away == 60);
    AtlasRelations_Write(&table, 0, 8)->calm = FAMILIAR;
    assert(!AtlasRelations_Find(&table, 0, 3));
    AtlasRelations_Clear(&table, 0, 7);
    assert(!AtlasRelations_Find(&table, 0, 7));
    AtlasRelations_Write(&table, 0, 9)->calm = FAMILIAR;
    assert(AtlasRelations_Read(&table, 0, 8)->calm == FAMILIAR);
#endif
    AtlasRelations_Reset(&table);
    for (unsigned i = 0; i < N; i++)
        for (unsigned j = 0; j < N; j++)
            if (i != j) AtlasRelations_Write(&table, i, j)->calm = 1;
    for (unsigned i = 0; i < N; i++)
    {
        unsigned count = 0;
        for (unsigned j = 0; j < N; j++)
            if (AtlasRelations_Read(&table, i, j)->calm) count++;
        assert(count == (N <= ATLAS_RELATIONS_DENSE_LIMIT ? N-1 : ATLAS_RELATIONS_PEERS));
    }
    AtlasRelations_Forget(&table, N-1);
    for (unsigned i = 0; i < N; i++)
    {
        assert(!AtlasRelations_Read(&table, N-1, i)->calm);
        assert(!AtlasRelations_Read(&table, i, N-1)->calm);
    }
    printf("PASS directed relations: %d actors, %zu bytes\n", N, sizeof(table));
}
