// SPDX-License-Identifier: GPL-3.0-or-later
// Included in GalaxyPadNewEngineHost. The engine checks jump eligibility again
// at confirmation, since the scene may have changed since the menu opened.
- (void)confirmJumpToGalaxy:(NSString *)name index:(int)index mission:(int)mission {
  NSString *title = [NSString stringWithFormat:@"Go to %@, Mission %d?", name, mission];
  UIAlertController *alert = [UIAlertController alertControllerWithTitle:title
    message:@"You’ll leave the current level. Stars you collect count toward your current save, even in locked galaxies."
    preferredStyle:UIAlertControllerStyleAlert];
  [alert addAction:[UIAlertAction actionWithTitle:@"Cancel" style:UIAlertActionStyleCancel handler:nil]];
  __weak GalaxyPadNewEngineHost *weakSelf = self;
  [alert addAction:[UIAlertAction actionWithTitle:@"Go" style:UIAlertActionStyleDefault handler:^(UIAlertAction *unused) {
    (void)unused;
    if (galaxypad_engine_level_go(index, mission)) return;
    // Wait for UIKit to finish dismissing the confirmation before presenting the error.
    dispatch_async(dispatch_get_main_queue(), ^{
      void (^showError)(void) = ^{
        UIAlertController *error = [UIAlertController alertControllerWithTitle:@"Level Select Unavailable"
          message:@"Return to normal gameplay and try again when you can pause."
          preferredStyle:UIAlertControllerStyleAlert];
        [error addAction:[UIAlertAction actionWithTitle:@"OK" style:UIAlertActionStyleDefault handler:nil]];
        [[weakSelf presenter] presentViewController:error animated:YES completion:nil];
        [weakSelf reconcile];
      };
      id<UIViewControllerTransitionCoordinator> transition = [weakSelf presenter].transitionCoordinator;
      if (![transition animateAlongsideTransition:nil completion:^(id<UIViewControllerTransitionCoordinatorContext> context) {
        (void)context;
        showError();
      }]) showError();
    });
  }]];
  [[self presenter] presentViewController:alert animated:YES completion:nil];
  [self reconcile];
}

- (UIMenu *)levelSelectMenu {
  __weak GalaxyPadNewEngineHost *weakSelf = self;
  UIDeferredMenuElement *catalog = [UIDeferredMenuElement elementWithUncachedProvider:
    ^(void (^complete)(NSArray<UIMenuElement *> *)) {
      NSArray<NSDictionary *> *galaxies = galaxypad_engine_levels();
      NSMutableArray<UIMenuElement *> *items = [NSMutableArray array];
      NSMutableArray<NSString *> *order = [NSMutableArray array];
      NSMutableDictionary<NSString *, NSMutableArray<UIMenu *> *> *domes = [NSMutableDictionary dictionary];
      NSUInteger total = 0;
      for (NSUInteger i = 0; i < galaxies.count; ++i) {
        NSDictionary *galaxy = galaxies[i];
        NSString *name = galaxy[@"name"];
        NSString *dome = galaxy[@"dome"];
        if (!domes[dome]) {
          domes[dome] = [NSMutableArray array];
          [order addObject:dome];
        }
        NSMutableArray<UIAction *> *missions = [NSMutableArray array];
        NSUInteger stars = 0;
        for (NSDictionary *mission in galaxy[@"missions"]) {
          int number = [mission[@"number"] intValue];
          NSString *kind = mission[@"kind"];
          BOOL owned = [mission[@"owned"] boolValue];
          if (owned) ++stars;
          NSString *title = [NSString stringWithFormat:@"Mission %d", number];
          if (kind.length) title = [title stringByAppendingFormat:@" · %@", kind];
          UIAction *go = [UIAction actionWithTitle:title image:[UIImage systemImageNamed:owned ? @"star.fill" : @"star"]
            identifier:nil handler:^(__kindof UIAction *unused) {
              (void)unused;
              [weakSelf confirmJumpToGalaxy:name index:(int)i mission:number];
            }];
          int clears = [mission[@"clears"] intValue];
          double best = [mission[@"bestSeconds"] doubleValue];
          NSString *record = clears ? [NSString stringWithFormat:@"%d %@", clears, clears == 1 ? @"clear" : @"clears"]
                                    : @"No recorded clears";
          if (best > 0 && std::isfinite(best)) {
            long seconds = std::lround(best);
            record = [record stringByAppendingFormat:@" · Best %ld:%02ld", seconds / 60, seconds % 60];
          }
          go.subtitle = record;
          go.accessibilityLabel = [title stringByAppendingString:owned ? @", star collected" : @", star uncollected"];
          if (![galaxy[@"canGo"] boolValue]) go.attributes = UIMenuElementAttributesDisabled;
          [missions addObject:go];
        }
        total += stars;
        UIMenu *menu = [UIMenu menuWithTitle:name children:missions];
        menu.subtitle = [NSString stringWithFormat:@"%lu of %lu %@", (unsigned long)stars,
          (unsigned long)missions.count, missions.count == 1 ? @"star" : @"stars"];
        [domes[dome] addObject:menu];
      }
      UIAction *summary = [UIAction actionWithTitle:[NSString stringWithFormat:@"%lu %@ in this file",
        (unsigned long)total, total == 1 ? @"star" : @"stars"]
        image:[UIImage systemImageNamed:@"star.fill"] identifier:nil handler:^(__kindof UIAction *unused) { (void)unused; }];
      summary.attributes = UIMenuElementAttributesDisabled;
      summary.subtitle = @"Clear counts and best times cover all files";
      [items addObject:summary];
      if (![galaxies.firstObject[@"canGo"] boolValue]) {
        UIAction *hint = [UIAction actionWithTitle:@"Level Select Unavailable" image:nil identifier:nil
          handler:^(__kindof UIAction *unused) { (void)unused; }];
        hint.subtitle = @"After the first Grand Star, try during normal gameplay";
        hint.attributes = UIMenuElementAttributesDisabled;
        [items addObject:hint];
      }
      for (NSString *dome in order) [items addObject:[UIMenu menuWithTitle:dome children:domes[dome]]];
      complete(items);
    }];
  return [UIMenu menuWithTitle:@"Level Select & Progress" image:[UIImage systemImageNamed:@"map"]
    identifier:@"galaxypad.menu.level-select" options:0 children:@[catalog]];
}
