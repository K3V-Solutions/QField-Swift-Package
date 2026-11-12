//
//  QFieldWrapper.m
//  QField
//
//  Created by Juan Carlos Aguilar Garcia on 24.06.25.
//


#import <Foundation/Foundation.h>
#import <QFieldEmbedded/QFieldEmbedded.h>
#import "QFieldMap.h"
#import <alloca.h>

// NULL or invalid UTF-8 must not reach Swift as nil: every string in the header is nonnull.
static NSString *toNSString(const char *cString) {
	NSString *string = cString ? [NSString stringWithUTF8String:cString] : nil;
	return string ?: @"";
}

@implementation QFieldMap : NSObject

// MARK: - ============ Initialization & Runtime ============

- (bool)bootQField {
	return qfe::boot(false) == 0;
}


- (bool)runQField {
	// Qt keeps argv for the lifetime of the process.
	static char *argv[] = {strdup(NSBundle.mainBundle.executablePath.fileSystemRepresentation), nullptr};
	// shortcut: QFieldEmbedded hands QgsApplication a reference to the stack-local argc of qfe::run, which
	// Qt reads again on the first widget(). Running 256 KB deeper keeps that dead slot out of reach of later
	// calls; remove once the framework keeps argc in static storage.
	volatile char *stackPad = (volatile char *)alloca(256 * 1024);
	stackPad[0] = 0;
	return qfe::run(1, argv) == 0;
}


- (bool)isRunning {
	return qfe::isRunning();
}


- (int)stop {
	return qfe::stop();
}


- (bool)widget:(UIView *)view {
	return qfe::widget(view) == 0;
}


- (CANVAS_ID)getWidgetCanvasId:(UIView *)view {
	return qfe::getWidgetCanvasId(view);
}


- (int)destroyWidget:(CANVAS_ID)canvasId {
	return qfe::destroyWidget(canvasId);
}


- (CANVAS_ID)allCanvases {
	return qfe::ALL_CANVASES;
}


// MARK: - ============ Project Loading ============

- (bool)loadProject:(NSString *)path zoomToProject:(bool)zoom absolutePath:(bool)absolute {
	return qfe::loadProject(path.UTF8String, zoom, absolute) == 0;
}


- (int)reloadProject:(bool)zoomToProject {
	return qfe::reloadProject(zoomToProject);
}


- (int)reloadAllLayers {
	return qfe::reloadAllLayers();
}


- (int)newProject {
	return qfe::newProject();
}


- (int)saveProjectAs:(NSString *)path absolutePath:(bool)absolute {
	return qfe::saveProjectAs(path.UTF8String, absolute);
}


// MARK: - ============ Result Set API (Cursor Pattern) ============

- (NSString *)getActiveResultSets {
	return toNSString(qfe::getActiveResultSets());
}


- (void)closeResultSet:(RESULTSET_ID)resultSetId {
	qfe::closeResultSet(resultSetId);
}


- (NSString *)getResultSetMetadata:(RESULTSET_ID)resultSetId {
	return toNSString(qfe::getResultSetMetadata(resultSetId));
}


- (long)getResultSetCount:(RESULTSET_ID)resultSetId {
	return qfe::getResultSetCount(resultSetId);
}


- (NSString *)fetchResultSetBatch:(RESULTSET_ID)resultSetId offset:(long)offset limit:(long)limit {
	return toNSString(qfe::fetchResultSetBatch(resultSetId, offset, limit));
}


// MARK: - ============ Layer Management ============

- (int)addLayerRoot:(NSString *)layerPath absolutePath:(bool)absolute {
	return qfe::addLayerRoot(layerPath.UTF8String, absolute);
}


- (int)addLayerGroup:(NSString *)layerPath expression:(NSString *)expression absolutePath:(bool)absolute {
	return qfe::addLayerGroup(layerPath.UTF8String, expression.UTF8String, absolute);
}


- (int)addLayerRootFromXml:(NSString *)qlrXml basePath:(nullable NSString *)basePath {
	return qfe::addLayerRootFromXml(qlrXml.UTF8String, basePath.UTF8String);
}


- (int)addLayerGroupFromXml:(NSString *)qlrXml expression:(NSString *)expression basePath:(nullable NSString *)basePath {
	return qfe::addLayerGroupFromXml(qlrXml.UTF8String, expression.UTF8String, basePath.UTF8String);
}


- (NSString *)getLayerId:(NSString *)expression {
	return toNSString(qfe::getLayerId(expression.UTF8String));
}


- (NSString *)getLayerTree {
	return toNSString(qfe::getLayerTree());
}


- (bool)getLayerVisibility:(NSString *)layerId {
	return qfe::getLayerVisibility(layerId.UTF8String);
}


- (void)setLayerVisibility:(NSString *)layerId visible:(bool)visible {
	qfe::setLayerVisibility(layerId.UTF8String, visible);
}


- (bool)toggleLayerVisibility:(NSString *)layerId {
	return qfe::toggleLayerVisibility(layerId.UTF8String);
}


- (bool)getGroupVisibility:(NSString *)expression {
	return qfe::getGroupVisibility(expression.UTF8String);
}


- (void)setGroupVisibility:(NSString *)expression visible:(bool)visible {
	qfe::setGroupVisibility(expression.UTF8String, visible);
}


- (bool)toggleGroupVisibility:(NSString *)expression {
	return qfe::toggleGroupVisibility(expression.UTF8String);
}


// MARK: - ============ Canvas State ============

- (double)getCanvasScale:(int)canvasId {
	return qfe::getCanvasScale(canvasId);
}


- (NSString *)getCanvasCenter:(int)canvasId {
	return toNSString(qfe::getCanvasCenter(canvasId));
}


- (NSString *)getCanvasExtent:(int)canvasId {
	return toNSString(qfe::getCanvasExtent(canvasId));
}


// MARK: - ============ Canvas Refresh ============

- (void)refreshCanvas:(CANVAS_ID)canvasId {
	qfe::refreshCanvas(canvasId);
}


- (void)refreshCanvasAllLayers:(CANVAS_ID)canvasId {
	qfe::refreshCanvasAllLayers(canvasId);
}


// MARK: - ============ Canvas Zoom ============

- (void)zoomIn:(int)canvasId {
	qfe::zoomCanvasIn(canvasId);
}


- (void)zoomOut:(int)canvasId {
	qfe::zoomCanvasOut(canvasId);
}


- (void)zoomCanvasToBookmark:(int)canvasId bookmarkName:(NSString *)bookmarkName {
	qfe::zoomCanvasToBookmark(canvasId, bookmarkName.UTF8String);
}


- (void)zoomCanvasToPoint:(int)canvasId x:(double)x y:(double)y scale:(double)scale {
	qfe::zoomCanvasToPoint(canvasId, x, y, scale);
}


- (void)zoomCanvasToVisibleExtent:(int)canvasId {
	qfe::zoomCanvasToVisibleExtent(canvasId);
}


- (void)zoomCanvasToProjectExtent:(int)canvasId {
	qfe::zoomCanvasToProjectExtent(canvasId);
}


- (void)zoomCanvasToRectangle:(int)canvasId xMin:(double)minX yMin:(double)minY xMax:(double)maxX yMax:(double)maxY {
	qfe::zoomCanvasToRectangle(canvasId, minX, minY, maxX, maxY);
}


- (void)moveUp:(int)canvasId {
	qfe::moveCanvasUp(canvasId);
}


- (void)moveDown:(int)canvasId {
	qfe::moveCanvasDown(canvasId);
}


- (void)moveLeft:(int)canvasId {
	qfe::moveCanvasLeft(canvasId);
}


- (void)moveRight:(int)canvasId {
	qfe::moveCanvasRight(canvasId);
}


// MARK: -============ Feature Queries ============

- (NSString *)queryFeaturesJSON:(NSString *)query {
	return toNSString(qfe::queryFeaturesJson(query.UTF8String));
}


- (RESULTSET_ID)queryFeaturesResultSet:(NSString *)query {
	return qfe::queryFeaturesResultSet(query.UTF8String);
}


// MARK: - ============ Feature Identification ============

- (void)registerCanvasIdentificationCallbackJSON:(int)canvasId completion:(void (^)(NSString *json))completion {
	_jsonCompletion = [completion copy];
	qfe::registerCanvasIdentificationCallbackJson(canvasId, jsonCallback);
}

static void (^_jsonCompletion)(NSString *);

static void jsonCallback(const char *json) {
	if (_jsonCompletion) {
		_jsonCompletion(toNSString(json));
	}
}


- (void)registerCanvasIdentificationCallbackResultSet:(int)canvasId completion:(void (^)(RESULTSET_ID resultSetId))completion {
	_resultSetCompletion = [completion copy];
	qfe::registerCanvasIdentificationCallbackResultSet(canvasId, resultSetCallback);
}

static void (^_resultSetCompletion)(RESULTSET_ID resultSetId);

static void resultSetCallback(RESULTSET_ID resultSetId) {
	if (_resultSetCompletion) {
		_resultSetCompletion(resultSetId);
	}
}


// MARK: - ============ Canvas Listeners ============

- (void)registerCanvasExtentChangedCallback:(int)canvasId completion:(void (^)(int canvasId, NSString *stateJson))completion {
	_canvasExtentChangedCompletion = [completion copy];
	static dispatch_once_t once;
	dispatch_once(&once, ^{
		qfe::registerCanvasExtentChangedCallback(canvasId, canvasExtentChangedCallback);
	});
}

static void (^_canvasExtentChangedCompletion)(int canvasId, NSString *stateJson);
static void canvasExtentChangedCallback(int canvasId, const char* stateJson) {
	if (_canvasExtentChangedCompletion) {
		_canvasExtentChangedCompletion(canvasId, toNSString(stateJson));
	}
}


- (void)registerCanvasRenderingChangedCallback:(int)canvasId completion:(void (^)(int canvasId, bool isRendering))completion {
	_canvasRenderingChangedCompletion = [completion copy];
	static dispatch_once_t once;
	dispatch_once(&once, ^{
		qfe::registerCanvasRenderingChangedCallback(canvasId, canvasRenderingChangedCallback);
	});
}

static void (^_canvasRenderingChangedCompletion)(int canvasId, bool isRendering);
static void canvasRenderingChangedCallback(int canvasId, bool isRendering) {
	if (_canvasRenderingChangedCompletion) {
		_canvasRenderingChangedCompletion(canvasId, isRendering);
	}
}


- (void)registerRuntimeBusyChangedCallback:(void (^)(bool busy))completion {
	_runtimeBusyChangedCompletion = [completion copy];
	static dispatch_once_t once;
	dispatch_once(&once, ^{
		qfe::registerRuntimeBusyChangedCallback(runtimeBusyChangedCallback);
	});
}

static void (^_runtimeBusyChangedCompletion)(bool busy);
static void runtimeBusyChangedCallback(bool busy) {
	if (_runtimeBusyChangedCompletion) {
		_runtimeBusyChangedCompletion(busy);
	}
}


// MARK: - ============ Virtual Layer ============

- (NSString *)addVirtualLayer:(NSString *)query name:(NSString *)name stylePath:(NSString *)stylePath absolute:(bool)absolute {
	return toNSString(qfe::addVirtualLayer(query.UTF8String, name.UTF8String, stylePath.UTF8String, absolute));
}


- (int)removeVirtualLayer:(NSString *)layerId {
	return qfe::removeVirtualLayer(layerId.UTF8String);
}


- (int)setVirtualLayerSql:(NSString *)layerId query:(NSString *)query {
	return qfe::setVirtualLayerSql(layerId.UTF8String, query.UTF8String);
}


- (int)setVirtualLayerStyle:(NSString *)layerId stylePath:(NSString *)stylePath absolute:(bool)absolute {
	return qfe::setVirtualLayerStyle(layerId.UTF8String, stylePath.UTF8String, absolute);
}


// MARK: - ============ Layer Styling ============

- (int)setLayerStyle:(NSString *)layerId qmlXml:(NSString *)qmlXml {
	return qfe::setLayerStyle(layerId.UTF8String, qmlXml.UTF8String);
}


- (int)setLayerStyleFile:(NSString *)layerId stylePath:(NSString *)stylePath absolutePath:(bool)absolute {
	return qfe::setLayerStyleFile(layerId.UTF8String, stylePath.UTF8String, absolute);
}


// MARK: - ============ Feature Selection ============

- (int)selectFeatures:(NSString *)layerId fidsJson:(NSString *)fidsJson behavior:(int)behavior {
	return qfe::selectFeatures(layerId.UTF8String, fidsJson.UTF8String, behavior);
}


- (int)selectFeaturesByExpression:(NSString *)layerId expression:(NSString *)expression behavior:(int)behavior {
	return qfe::selectFeaturesByExpression(layerId.UTF8String, expression.UTF8String, behavior);
}


- (int)selectAllFeatures:(NSString *)layerId {
	return qfe::selectAllFeatures(layerId.UTF8String);
}


- (int)invertSelection:(NSString *)layerId {
	return qfe::invertSelection(layerId.UTF8String);
}


- (int)clearSelection:(NSString *)layerId {
	return qfe::clearSelection(layerId.UTF8String);
}


- (NSString *)getSelectedFeatureIds:(NSString *)layerId {
	return toNSString(qfe::getSelectedFeatureIds(layerId.UTF8String));
}


- (int)getSelectedFeatureCount:(NSString *)layerId {
	return qfe::getSelectedFeatureCount(layerId.UTF8String);
}


- (void)zoomCanvasToSelection:(int)canvasId layerId:(NSString *)layerId {
	qfe::zoomCanvasToSelection(canvasId, layerId.UTF8String);
}


// MARK: - ============ Scripting ============

// The returned buffer is only valid until the next script call, toNSString copies it.
- (NSString *)runScript:(NSString *)source argsJson:(nullable NSString *)argsJson {
	return toNSString(qfe::runScript(source.UTF8String, argsJson.UTF8String));
}


- (NSString *)runScriptFile:(NSString *)path absolutePath:(bool)absolute argsJson:(nullable NSString *)argsJson {
	return toNSString(qfe::runScriptFile(path.UTF8String, absolute, argsJson.UTF8String));
}


- (void)resetScriptEngine {
	qfe::resetScriptEngine();
}


@end
