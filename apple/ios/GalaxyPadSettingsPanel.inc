// SPDX-License-Identifier: GPL-3.0-or-later
// One settings tree for touch and gamepad. UIControl dispatches the original UIActions.
#include "../shared/GalaxyPadMenuInput.h"

@interface GalaxyPadSettingsPanel : UIView <UITableViewDataSource, UITableViewDelegate>
@property(nonatomic,copy) UIMenu *(^root)(void);
@property(nonatomic,copy) UIMenu *(^levels)(void);
@property(nonatomic,copy) BOOL (^perform)(UIAction *);
@property(nonatomic,copy) void (^dismiss)(void);
- (void)resetInput;
- (void)readX:(float)x y:(float)y a:(BOOL)a b:(BOOL)b menu:(BOOL)menu;
- (void)reload;
@end

@implementation GalaxyPadSettingsPanel {
    UITableView *_table;
    UIView *_card;
    UILabel *_title, *_hint;
    UIButton *_back, *_done;
    NSMutableArray<NSString *> *_path;
    NSMutableArray<NSNumber *> *_positions;
    NSArray<UIMenuElement *> *_items;
    NSInteger _focus;
    galaxypad::MenuInput _input;
}

- (instancetype)initWithFrame:(CGRect)frame {
    if (!(self=[super initWithFrame:frame])) return nil;
    self.accessibilityViewIsModal=YES;
    self.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
    self.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;
    self.backgroundColor=[UIColor colorWithWhite:0 alpha:0.46];
    UIButton *shade=[UIButton buttonWithType:UIButtonTypeCustom];
    shade.frame=self.bounds;
    shade.autoresizingMask=self.autoresizingMask;
    shade.isAccessibilityElement=NO;
    [shade addTarget:self action:@selector(closePanel) forControlEvents:UIControlEventTouchUpInside];
    [self addSubview:shade];
    _card=[UIView new];
    _card.layer.cornerRadius=22;
    _card.layer.cornerCurve=kCACornerCurveContinuous;
    _card.clipsToBounds=YES;
    _card.backgroundColor=[UIColor colorWithRed:.075 green:.09 blue:.14 alpha:.98];
    _card.tintColor=UIColor.systemCyanColor;
    [self addSubview:_card];
    _title=[UILabel new];
    _title.textAlignment=NSTextAlignmentCenter;
    _title.font=[UIFont systemFontOfSize:19 weight:UIFontWeightSemibold];
    _title.adjustsFontSizeToFitWidth=YES;
    _title.minimumScaleFactor=.7;
    _title.accessibilityTraits=UIAccessibilityTraitHeader;
    [_card addSubview:_title];
    _back=[UIButton buttonWithType:UIButtonTypeSystem];
    [_back setImage:[UIImage systemImageNamed:@"chevron.left"] forState:UIControlStateNormal];
    _back.accessibilityLabel=@"Back";
    [_back addTarget:self action:@selector(goBack) forControlEvents:UIControlEventTouchUpInside];
    [_card addSubview:_back];
    _done=[UIButton buttonWithType:UIButtonTypeSystem];
    [_done setTitle:@"Done" forState:UIControlStateNormal];
    [_done addTarget:self action:@selector(closePanel) forControlEvents:UIControlEventTouchUpInside];
    [_card addSubview:_done];
    _table=[[UITableView alloc] initWithFrame:CGRectZero style:UITableViewStylePlain];
    _table.accessibilityIdentifier=@"galaxypad.settings.rows";
    _table.dataSource=self;
    _table.delegate=self;
    _table.backgroundColor=UIColor.clearColor;
    _table.estimatedRowHeight=58;
    _table.rowHeight=UITableViewAutomaticDimension;
    _table.contentInsetAdjustmentBehavior=UIScrollViewContentInsetAdjustmentNever;
    [_card addSubview:_table];
    _hint=[UILabel new];
    _hint.textAlignment=NSTextAlignmentCenter;
    _hint.font=[UIFont systemFontOfSize:13 weight:UIFontWeightMedium];
    _hint.textColor=UIColor.secondaryLabelColor;
    _hint.adjustsFontSizeToFitWidth=YES;
    [_card addSubview:_hint];
    _path=[NSMutableArray array];
    _positions=[NSMutableArray array];
    return self;
}

- (void)layoutSubviews {
    [super layoutSubviews];
    CGRect safe=UIEdgeInsetsInsetRect(self.bounds,self.safeAreaInsets);
    CGFloat w=MIN(450,MAX(0,safe.size.width-24)), h=MIN(620,MAX(0,safe.size.height-24));
    _card.frame=CGRectMake(CGRectGetMaxX(safe)-w-12,CGRectGetMidY(safe)-h/2,w,h);
    _back.frame=CGRectMake(4,4,48,48);
    _done.frame=CGRectMake(w-70,4,66,48);
    _title.frame=CGRectMake(60,4,MAX(0,w-130),48);
    _table.frame=CGRectMake(0,56,w,MAX(0,h-96));
    _hint.frame=CGRectMake(12,h-40,MAX(0,w-24),40);
}

- (void)closePanel { if (self.dismiss) self.dismiss(); }
- (BOOL)accessibilityPerformEscape { [self goBack]; return YES; }
- (void)resetInput { _input={}; }

- (NSArray *)rows:(UIMenu *)menu {
    NSMutableArray *rows=[NSMutableArray array];
    for (UIMenuElement *item in menu.children) {
        if ([item isKindOfClass:UIMenu.class] && (((UIMenu *)item).options & UIMenuOptionsDisplayInline))
            [rows addObjectsFromArray:[self rows:(UIMenu *)item]];
        else if (![item isKindOfClass:UIAction.class] || !(((UIAction *)item).attributes & UIMenuElementAttributesHidden))
            [rows addObject:item];
    }
    return rows;
}

- (BOOL)enabled:(NSInteger)i {
    if (i<0 || i>=(NSInteger)_items.count) return NO;
    UIMenuElement *item=_items[i];
    return [item isKindOfClass:UIMenu.class] || ([item isKindOfClass:UIAction.class] &&
        !(((UIAction *)item).attributes & UIMenuElementAttributesDisabled));
}

- (void)reveal {
    if (![self enabled:_focus]) return;
    NSIndexPath *index=[NSIndexPath indexPathForRow:_focus inSection:0];
    [_table selectRowAtIndexPath:index animated:NO scrollPosition:UITableViewScrollPositionNone];
    [_table scrollToRowAtIndexPath:index atScrollPosition:UITableViewScrollPositionNone animated:NO];
}

- (void)reload {
    UIMenu *menu=self.root();
    NSArray *rows=[self rows:menu];
    NSUInteger depth=0;
    // The Show Touch Controls row can appear/disappear while a submenu
    // is open. Keep the same branch and restore the updated parent index.
    for (NSString *name in _path) {
        NSUInteger index=[rows indexOfObjectPassingTest:^BOOL(UIMenuElement *row,NSUInteger i,BOOL *stop) {
            (void)i; (void)stop;
            return [row isKindOfClass:UIMenu.class] && [row.title isEqualToString:name];
        }];
        if (index==NSNotFound) index=_positions[depth].unsignedIntegerValue; // Volume title includes the current value.
        if (index>=rows.count || ![rows[index] isKindOfClass:UIMenu.class]) break;
        _positions[depth]=@(index);
        menu=rows[index];
        if ([menu.identifier isEqualToString:@"galaxypad.menu.level-select"] && self.levels) menu=self.levels();
        rows=[self rows:menu];
        ++depth;
    }
    if (depth<_path.count) {
        NSRange stale=NSMakeRange(depth,_path.count-depth);
        [_positions removeObjectsInRange:stale];
        [_path removeObjectsInRange:stale];
    }
    _items=rows;
    _title.text=menu.title;
    _back.hidden=!depth;
    _hint.text=depth ? @"A  Select      B  Back      Menu  Close" : @"A  Select      B  Close      LB + Menu  Open";
    if (![self enabled:_focus]) {
        _focus=0;
        while (_focus<(NSInteger)_items.count && ![self enabled:_focus]) ++_focus;
    }
    [_table reloadData];
    [self layoutIfNeeded];
    [_table layoutIfNeeded];
    [self reveal];
}

- (void)goBack {
    if (!_path.count) { [self closePanel]; return; }
    _focus=_positions.lastObject.integerValue;
    [_positions removeLastObject];
    [_path removeLastObject];
    [self reload];
}

- (void)activate:(NSInteger)i enterOnly:(BOOL)enterOnly {
    if (![self enabled:i]) return;
    UIMenuElement *item=_items[i];
    if ([item isKindOfClass:UIMenu.class]) {
        [_path addObject:item.title];
        [_positions addObject:@(i)];
        _focus=0;
        [_table setContentOffset:CGPointZero animated:NO];
        [self reload];
    } else if (!enterOnly) {
        _focus=i;
        if (self.perform((UIAction *)item)) [self reload];
        else [self closePanel];
    }
}

- (void)readX:(float)x y:(float)y a:(BOOL)a b:(BOOL)b menu:(BOOL)menu {
    using S=galaxypad::MenuStep;
    S step=_input.read(x,y,a,b,menu,CACurrentMediaTime());
    switch (step) {
    case S::Up: case S::Down: {
        NSInteger delta=step==S::Up ? -1 : 1;
        for (NSInteger i=_focus+delta;i>=0 && i<(NSInteger)_items.count;i+=delta) {
            if ([self enabled:i]) { _focus=i; [self reveal]; break; }
        }
        break;
    }
    case S::Right: case S::Enter: [self activate:_focus enterOnly:step==S::Right]; break;
    case S::Back: [self goBack]; break;
    case S::Close: [self closePanel]; break;
    case S::None: break;
    }
}

- (NSInteger)tableView:(UITableView *)table numberOfRowsInSection:(NSInteger)section {
    (void)table; (void)section; return _items.count;
}
- (UITableViewCell *)tableView:(UITableView *)table cellForRowAtIndexPath:(NSIndexPath *)index {
    UITableViewCell *cell=[table dequeueReusableCellWithIdentifier:@"setting"];
    if (!cell) {
        cell=[[UITableViewCell alloc] initWithStyle:UITableViewCellStyleSubtitle reuseIdentifier:@"setting"];
        cell.backgroundColor=UIColor.clearColor;
        cell.selectedBackgroundView=[UIView new];
        cell.selectedBackgroundView.backgroundColor=[UIColor colorWithRed:.09 green:.30 blue:.48 alpha:1];
    }
    UIMenuElement *item=_items[index.row];
    BOOL submenu=[item isKindOfClass:UIMenu.class], enabled=[self enabled:index.row];
    UIAction *action=submenu ? nil : (UIAction *)item;
    UIListContentConfiguration *content=[UIListContentConfiguration subtitleCellConfiguration];
    content.text=item.title;
    content.secondaryText=item.subtitle;
    content.image=item.image;
    content.textProperties.numberOfLines=0;
    content.secondaryTextProperties.numberOfLines=0;
    content.directionalLayoutMargins=NSDirectionalEdgeInsetsMake(14,18,14,12);
    content.textProperties.color= !enabled ? UIColor.secondaryLabelColor :
        (action.attributes & UIMenuElementAttributesDestructive) ? UIColor.systemRedColor : UIColor.labelColor;
    cell.contentConfiguration=content;
    cell.accessoryType=submenu ? UITableViewCellAccessoryDisclosureIndicator :
        action.state==UIMenuElementStateOn ? UITableViewCellAccessoryCheckmark : UITableViewCellAccessoryNone;
    cell.accessibilityTraits=UIAccessibilityTraitButton | (enabled ? 0 : UIAccessibilityTraitNotEnabled);
    cell.accessibilityValue=action.state==UIMenuElementStateOn ? @"On" : nil;
    return cell;
}
- (NSIndexPath *)tableView:(UITableView *)table willSelectRowAtIndexPath:(NSIndexPath *)index {
    (void)table; return [self enabled:index.row] ? index : nil;
}
- (void)tableView:(UITableView *)table didSelectRowAtIndexPath:(NSIndexPath *)index {
    (void)table; [self activate:index.row enterOnly:NO];
}
@end
