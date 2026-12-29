// SPDX-License-Identifier: GPL-3.0-or-later
// New engine only. Keep defaults in one place for the menu, startup and reset.
- (NSDictionary<NSString *,NSNumber *> *)playDefaults {
  return @{@"orbit":@NO, @"speedX":@3, @"speedY":@3, @"invertX":@NO, @"invertY":@NO,
           @"cameraZone":@15, @"moveZone":@15, @"apex":@NO, @"holdAim":@NO, @"odyssey":@NO, @"dive":@NO};
}

- (void)applyPlayOptions {
  NSUserDefaults *defaults = NSUserDefaults.standardUserDefaults;
  NSDictionary *fallback = [self playDefaults];
  int (^value)(NSString *) = ^int(NSString *key) {
    return [([defaults objectForKey:[@"galaxypad.play." stringByAppendingString:key]] ?: fallback[key]) intValue];
  };
  _controllers.orbitEnabled = value(@"orbit");
  _controllers.holdR3ToAim = value(@"holdAim");
  _controllers.apexPaddles = value(@"apex");
  _controllers.pointWithLeftStick = [defaults integerForKey:@"galaxypad.qol.leftStick"] == 3;
  [_controllers setMoveDeadZone:value(@"moveZone") / 100.f];
  galaxypad_engine_camera_options(value(@"orbit"), value(@"speedX"), value(@"speedY"),
      value(@"invertX"), value(@"invertY"), value(@"cameraZone") / 100.f);
  galaxypad_engine_movement(value(@"odyssey"), value(@"dive"));
}

- (NSArray<UIMenuElement *> *)playMenus {
  __weak GalaxyPadNewEngineHost *weakSelf = self;
  NSUserDefaults *defaults = NSUserDefaults.standardUserDefaults;
  NSDictionary *fallback = [self playDefaults];
  NSNumber *(^read)(NSString *) = ^NSNumber *(NSString *key) {
    return [defaults objectForKey:[@"galaxypad.play." stringByAppendingString:key]] ?: fallback[key];
  };
  void (^save)(NSString *, NSNumber *) = ^(NSString *key, NSNumber *value) {
    [defaults setObject:value forKey:[@"galaxypad.play." stringByAppendingString:key]];
    GalaxyPadNewEngineHost *host = weakSelf;
    if (!host) return;
    [host applyPlayOptions];
    [host->_overlay refreshMenuButton];
  };
  UIAction *(^toggle)(NSString *, NSString *, NSString *) = ^UIAction *(NSString *key, NSString *name, NSString *hint) {
    UIAction *action = [UIAction actionWithTitle:name image:nil identifier:nil handler:^(UIAction * __unused sender) {
      save(key, @(!read(key).boolValue));
    }];
    action.subtitle = hint;
    action.state = read(key).boolValue ? UIMenuElementStateOn : UIMenuElementStateOff;
    return action;
  };
  UIMenu *(^select)(NSString *, NSString *, BOOL) = ^UIMenu *(NSString *key, NSString *name, BOOL percent) {
    NSMutableArray *actions = [NSMutableArray array];
    for (NSNumber *v in (percent ? @[@0,@5,@10,@15,@20,@25,@30] : @[@1,@2,@3,@4,@5])) {
      NSString *title = percent ? [NSString stringWithFormat:@"%@%%",v] : v.stringValue;
      UIAction *action = [UIAction actionWithTitle:title image:nil identifier:nil handler:^(UIAction * __unused sender) { save(key,v); }];
      action.state = [v isEqual:read(key)] ? UIMenuElementStateOn : UIMenuElementStateOff;
      [actions addObject:action];
    }
    return [UIMenu menuWithTitle:name image:nil identifier:nil options:UIMenuOptionsSingleSelection children:actions];
  };
  UIMenu *camera = [UIMenu menuWithTitle:@"Camera" image:[UIImage systemImageNamed:@"camera.rotate"]
    identifier:nil options:0 children:@[
      toggle(@"orbit",@"Orbit Camera",read(@"holdAim").boolValue ? @"Hold R3 to aim. Release to orbit." : @"Click R3 for pointer aim. Click again to recenter and orbit."),
      select(@"speedX",@"Horizontal Speed",NO),select(@"speedY",@"Vertical Speed",NO),
      toggle(@"invertX",@"Invert Horizontal",nil),toggle(@"invertY",@"Invert Vertical",nil),
      select(@"cameraZone",@"Camera Dead Zone",YES)]];
  UIAction *dive = toggle(@"dive",@"Jump to Dive",@"Press Jump during a ground pound");
  if (!read(@"odyssey").boolValue) dive.attributes = UIMenuElementAttributesDisabled;
  UIMenu *movement = [UIMenu menuWithTitle:@"Movement" image:[UIImage systemImageNamed:@"figure.run"]
    identifier:nil options:0 children:@[
      toggle(@"odyssey",@"Odyssey Movement",@"Use alternate movement physics and jumps"),dive,
      select(@"moveZone",@"Left Stick Dead Zone",YES)]];
  UIDeferredMenuElement *device = [UIDeferredMenuElement elementWithUncachedProvider:^(void (^completion)(NSArray<UIMenuElement *> *)) {
    GalaxyPadNewEngineHost *host = weakSelf;
    if (!host) { completion(@[]); return; }
    NSUInteger count = [host->_controllers paddleCount];
    if (!count) { completion(@[]); return; }
    completion(@[toggle(@"apex",@"Use Separate Paddles",@"1 Aim · 2 Spin · 3 Jump · 4 Crouch")]);
  }];
  UIAction *mapping = [UIAction actionWithTitle:@"Controller Button Mapping…"
      image:[UIImage systemImageNamed:@"gamecontroller"] identifier:nil handler:^(UIAction * __unused sender) {
    GalaxyPadNewEngineHost *host = weakSelf;
    if (host) [host gameOverlayRequestsControllerMapping:host->_overlay];
  }];
  mapping.subtitle = @"Mirrored paddles share the button’s action";
  UIMenu *apex = [UIMenu menuWithTitle:@"Flydigi Apex 5" image:[UIImage systemImageNamed:@"gamecontroller"]
      identifier:nil options:0 children:@[
        toggle(@"orbit",@"Orbit Camera",@"Use the right stick to rotate the camera"),
        toggle(@"holdAim",@"Hold R3 to Aim",@"With orbit on, hold R3 or a paddle mapped to R3. Release to orbit."),
        [_overlay leftStickMenu], mapping, device]];
  apex.subtitle = _controllers.motionController.vendorName ?: @"Configure controller shortcuts";
  return @[camera,movement,apex,[self levelSelectMenu]];
}
