#ifndef ATLAS_RULES_V1_H
#define ATLAS_RULES_V1_H

/* Reviewer-owned candidate interfaces. See docs/atlas/INSTANT_QUEUE.md.
 * These fixed-width inputs are local calls, never a save or network layout. */
#include <stdint.h>
#define AR_INVALID UINT32_MAX

enum ArEvent { AR_KIND, AR_FEED, AR_FAVORITE, AR_PROTECT, AR_HARM, AR_WITNESS };
enum ArTemper { AR_TIMID, AR_STEADY, AR_BOLD };
enum ArFood { AR_REFUSE, AR_ACCEPT, AR_PREFER };
enum ArResponse { AR_FLEE, AR_HOLD, AR_APPROACH };
enum ArCommand { AR_STAY, AR_FOLLOW, AR_RIDE, AR_RETURN };
enum ArTravel { AR_REMAIN, AR_SEEK_FOOD, AR_SEEK_SHELTER, AR_DISPERSE };

uint32_t ar_trust(uint8_t score, uint8_t event, uint8_t temper);
uint32_t ar_food(uint8_t edible, uint8_t favorites, uint8_t kind, uint8_t hunger);
uint32_t ar_response(uint8_t trust, uint8_t temper, uint8_t threat, uint8_t distance);
uint32_t ar_command(uint8_t trust, uint8_t capabilities, uint8_t command,
                    uint8_t threatened, uint8_t knownDestination);
uint32_t ar_recovery(uint8_t stock, uint8_t capacity, uint32_t last,
                     uint32_t now, uint32_t period);
uint32_t ar_claim(uint8_t eligible, uint8_t firstHunger, uint8_t secondHunger,
                  uint8_t tieWinner);
uint32_t ar_travel(uint8_t food, uint8_t population, uint8_t capacity,
                   uint8_t hazard, uint8_t blocked);

struct ArPlaces {
    uint32_t ids[4];
    uint8_t count;
};
uint32_t ar_remember(struct ArPlaces *places, uint32_t placeId);
#endif
