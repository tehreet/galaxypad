// SPDX-License-Identifier: GPL-3.0-or-later
#import <Foundation/Foundation.h>
#include "../shared/GalaxyPadInput.h"
@class GCController;
// Main-thread owner of the SunPad-derived controller reconciliation adapter.
@interface GalaxyPadControllers : NSObject
@property(nonatomic, copy) void (^inputChanged)(galaxypad::InputState state);
// View/Options toggles app pause; Menu sends original Wii Plus through inputChanged.
@property(nonatomic, copy) void (^openSettings)(void);
@property(nonatomic, copy) BOOL (^settingsInput)(float x, float y, BOOL a, BOOL b, BOOL menu);
@property(nonatomic, copy) void (^leftStickClicked)(void);
@property(nonatomic, copy) void (^pauseRequested)(void);
@property(nonatomic, copy) void (^ownershipChanged)(void);
@property(nonatomic, copy) BOOL (^inputAllowed)(void);
@property(nonatomic, copy) BOOL (^pauseToggleAllowed)(void);
@property(nonatomic) BOOL orbitEnabled;
@property(nonatomic) BOOL apexPaddles;
@property(nonatomic) BOOL holdR3ToAim;
@property(nonatomic) BOOL pointWithLeftStick;
@property(nonatomic, copy) void (^orbitChanged)(float x, float y, BOOL recenter);
@property(nonatomic, copy) void (^pointChanged)(BOOL held);
- (void)setMoveDeadZone:(float)value;
- (NSUInteger)paddleCount;
@property(nonatomic, copy) void (^aimChanged)(float x, float y, BOOL recenter);
@property(nonatomic, readonly) GCController *motionController;
// Read-only diagnostics; does not consume events or reset controller state.
- (NSString *)diagnosticSnapshot;
- (void)start;
- (void)reset;
- (void)reconcile;
- (void)reloadMapping;
@end
// Player 1, whom the touch controls also drive, has a controller: the one this
// adapter owns, which it marks GCControllerPlayerIndex1 before reporting
// ownershipChanged. A controller left in a later slot does not count.
FOUNDATION_EXPORT BOOL GalaxyPadTouchPlayerHasController(NSArray<GCController *> *controllers);
