// World_HandleTouchEvent (src/touch_event.cpp, 0x10091e10): the game's hook for touches reported by the collision test.
// This is the one declaration of the hook, its event ids and the camera mode call only it uses.
#ifndef GURUMIN_TOUCH_EVENT_H
#define GURUMIN_TOUCH_EVENT_H

// The collision test (Node::CollideModel, Node::CollideProbesWithMesh) calls the hook through DAT_11b044fc with
// (event, code, flag). `event` is the collision group of the node that was touched (see below) or one of the
// contact events of node_collision.h, `code` is the touched node (as an int) or the colour value of the touching
// model, and `flag` is 1 when the touch begins (other values: it goes on or ends).
// Sets up the effect the touched group stands for and returns 0. Events the hook does not know are passed on to the
// script engine's event list when the script system runs.
int World_HandleTouchEvent(int event, int code, int flag);

// Groups of nodes that hurt the player (only while the player is not locked by a mode, DAT_104c00d0 == 0).
#define TOUCH_LIGHT_HIT 50200        // the light attack: damage by difficulty, see World_HandleTouchEvent
#define TOUCH_HEAVY_HIT 50201        // the heavy attack
// Respawn points: the event is the key stored in DAT_1030c1f8[i] when the map is set up (the first 100 are respawn
// point keys). Touching one starts a fade and makes it the current respawn point.
#define TOUCH_RESPAWN_FIRST 50000
#define TOUCH_RESPAWN_END 50100
// Pads and zones: each sets a counter or request that the frame step consumes.
#define TOUCH_PAD_1 70001            // DAT_104c01c8 = TOUCH_PAD_FRAMES
#define TOUCH_PAD_2 70002            // DAT_104c01cc
#define TOUCH_PAD_3 70003            // DAT_104c01d8
#define TOUCH_PAD_4 70004            // DAT_104c01d0
#define TOUCH_PAD_5 70005            // DAT_104c01d4
#define TOUCH_ZONE_55 55             // DAT_104c023d = 14 unless the costume is the one with three pointer nodes
#define TOUCH_ZONE_56 56             // starts mode 20000 when nothing locks the player and no greeting is on
#define TOUCH_ZONE_57 57             // same, mode 30000; the zone's own counter DAT_104c025d is restarted
#define TOUCH_ZONE_58 58             // turns the controlled character to the far heading unless it is high enough
#define TOUCH_RESTORE_SPOT 55555     // while health is not full: resets the battle state and starts mode 200
#define TOUCH_CAMERA_PATH_FIRST 99800   // events 99800..99831 select camera path (event % 100)
#define TOUCH_CAMERA_PATH_END 99832
#define TOUCH_CAMERA_PATH_CLEAR 99700   // leaves the current camera path
#define TOUCH_OBSTACLE 99998         // the player touched the obstacle node `code` it can leap over

#define TOUCH_PAD_FRAMES 3           // frames a pad stays pressed
#define TOUCH_RESPAWN_MODE 0x13e2    // DAT_104c00d0 while the respawn fade runs
#define TOUCH_RESPAWN_FADE_FRAMES 30
#define TOUCH_RESPAWN_FADE_TARGET 100.0f

// Camera mode 1 (camera.cpp, 0x1016a8c0).
extern "C" int FUN_1016a8c0(void);

#endif
