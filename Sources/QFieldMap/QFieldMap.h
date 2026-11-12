//
//  QFieldMap.h
//  QField
//
//  Created by Juan Carlos Aguilar Garcia on 24.06.25.
//


#import <Foundation/Foundation.h>
#import <UIKit/UIKit.h>

NS_ASSUME_NONNULL_BEGIN

@interface QFieldMap : NSObject


/**
 * @brief Type alias for canvas handles
 *
 * Canvas IDs are assigned starting from 1000.
 */
typedef int CANVAS_ID;


/**
 * @brief Type alias for result set handles
 *
 * Result set IDs are assigned starting from 2000 to avoid collision with CANVAS_ID.
 * Used by queryFeaturesResultSet() and identification callbacks.
 */
typedef int RESULTSET_ID;


// MARK: - ============ Initialization & Runtime ============

/**
 * @brief Initializes the QFieldEmbedded system on iOS (must be called from main thread).
 *
 * This function performs the necessary startup routines required to initialize
 * the QFieldEmbedded environment. It configures the QGIS backend for iOS and
 * must be called from the main UI thread before any other API functions.
 *
 * @return true on successful initialization
 */
- (bool) bootQField;


/**
 * @brief Starts the QGIS application backend. Call after a successful bootQField.
 *
 * @return true on success
 */
- (bool) runQField;


/**
 * @brief Whether runQField has started the Qt runtime.
 */
- (bool) isRunning;


/**
 * @brief Frees the project and the caches, keeping the runtime and the canvases alive.
 *
 * Resets the script engine, closes all result sets, removes all layers, and releases the
 * caches that can be rebuilt. Canvases go blank; loadProject fills them again. Destroy
 * them first with destroyWidget to reclaim the most memory.
 *
 * The runtime itself lives as long as the process: Qt and QGIS cannot be restarted in-process.
 *
 * Call from the main thread, outside of any callback of this API.
 *
 * @return 0 on success, -2 if the runtime is not running
 */
- (int) stop;


/**
 * @brief Creates a QField map canvas within the specified UIView container.
 *
 * This function creates a new interactive map canvas and embeds it within the
 * provided UIView container. The canvas will handle map rendering, user interactions,
 * and layer management. Call this after successful `boot()` and `run()` execution.
 * Use getWidgetCanvasId afterwards to get the ID of the new canvas.
 *
 * @param view The UIView that will contain the map canvas
 * @return true on success
 */
- (bool) widget:(UIView *)view;


/**
 * @brief Gets the canvas ID of the map canvas embedded in a UIView container.
 *
 * Use it after widget: to address that canvas, for example with destroyWidget.
 *
 * @param view The UIView passed to widget:
 * @return The canvas ID (the newest if the container holds several), or -1 if it holds none
 */
- (CANVAS_ID) getWidgetCanvasId:(UIView *)view;


/**
 * @brief Destroys a map canvas and removes its view from the container.
 *
 * The canvas ID becomes invalid immediately, and the callbacks registered for it are dropped.
 * Its memory is freed on the next run loop turn. The container stays usable: call widget:
 * to embed a new canvas. The project is not affected, call stop to free it as well.
 *
 * Call from the main thread.
 *
 * @param canvasId The canvas to destroy (not allCanvases)
 * @return 0 on success, -2 if the canvas is unknown, -1 on failure
 */
- (int) destroyWidget:(CANVAS_ID)canvasId;


/**
 * @brief Special constant representing all active canvases.
 *
 * Pass this value to single-canvas functions to apply the operation to all canvases.
 */
- (CANVAS_ID)allCanvases;


// MARK: - ============ Project Loading ============

/**
 * @brief Loads a QGIS project file into the map canvas.
 *
 * This function loads a QGIS project (.qgs or .qgz) file and displays it
 * in all active map canvases. The project path can be relative to the app
 * bundle or absolute.
 *
 * @param path Path to the QGIS project file to load
 * @param zoom Whether to zoom the canvas to fit the project extent
 * @param absolute Whether the path is absolute (true) or relative to app bundle (false)
 * @return true on success
 */
- (bool) loadProject:(NSString *)path zoomToProject:(bool)zoom absolutePath:(bool)absolute;


/**
 * @brief Reloads the currently loaded project from disk (re-reads the .qgs/.qgz file).
 *
 * Use when the project file or its source files changed structurally. Heavier
 * than reloadAllLayers.
 *
 * @param zoomToProject Whether to re-zoom to the project extent (false preserves the current view)
 * @return 0 on success, non-zero error code on failure (e.g. no project loaded)
 */
- (int) reloadProject:(bool)zoomToProject;


/**
 * @brief Reloads every layer's data provider project-wide (QgsProject::reloadAllLayers()).
 *
 * Use when a source file's data changed. Lighter than reloadProject and preserves the view.
 *
 * @return 0 on success, non-zero error code on failure (e.g. no project loaded)
 */
- (int) reloadAllLayers;


/**
 * @brief Replaces the current project with a new blank project (QgsProject::clear()).
 *
 * Closes all result sets and removes all layers. Canvases go blank but keep their
 * extent: after adding layers, call zoomCanvasToVisibleExtent to frame them.
 * Unsaved changes are lost.
 *
 * @return 0 on success, non-zero error code on failure
 */
- (int) newProject;


/**
 * @brief Saves the current project to a new file, which becomes the project's file.
 *
 * An existing file is overwritten. The directory must exist. The extension selects
 * the format: .qgz for a zipped project, anything else for plain XML (use .qgs).
 * On failure the project keeps its previous file.
 *
 * @param path Path of the project file to write
 * @param absolute Whether the path is absolute (true) or relative to app bundle (false).
 *                 The bundle is read-only on a device, so use an absolute path, e.g. in Documents.
 * @return 0 on success, non-zero error code on failure
 */
- (int) saveProjectAs:(NSString *)path absolutePath:(bool)absolute;


// MARK: - ============ Result Set API (Cursor Pattern) ============

/**
 * @brief Gets list of all active result set IDs as JSON.
 *
 * Useful for debugging and cleanup operations.
 *
 * @return JSON object {"type": "ActiveResultSets", "resultSets": [2001, 2002, ...]}
 */
- (NSString *)getActiveResultSets;


/**
 * @brief Closes and frees a result set.
 *
 * Releases all resources associated with the result set.
 * The result set ID becomes invalid after this call.
 *
 * @param resultSetId The result set handle to close
 */
- (void) closeResultSet:(RESULTSET_ID)resultSetId;


/**
 * @brief Gets metadata about a result set as JSON.
 *
 * Returns: {"id": int, "type": "Sql"|"Identify", "featureCount": int, "sourceQuery": string, ...}.
 * SQL result sets carry "fields", "geometryType" and "crs" at the top level,
 * identify result sets carry them per layer in "layers".
 *
 * @param resultSetId The result set handle
 * @return JSON string with metadata, or empty string if not found
 */
- (NSString *)getResultSetMetadata:(RESULTSET_ID) resultSetId;


/**
 * @brief Gets the total count of features in a result set.
 *
 * @param resultSetId The result set handle
 * @return Feature count, or -1 on error
 */
- (long)getResultSetCount:(RESULTSET_ID) resultSetId;


/**
 * @brief Fetches a batch of features from a result set.
 *
 * Supports random access via offset/limit parameters.
 *
 * @param resultSetId The result set handle
 * @param offset Starting position (0-based)
 * @param limit Maximum features to return (-1 for all remaining)
 * @return GeoJSON FeatureCollection with offset/limit/total/returned, or empty string on error
 */
- (NSString *) fetchResultSetBatch:(RESULTSET_ID)resultSetId offset:(long)offset limit:(long)limit;



// MARK: - ============ Layer Management ============

/**
 * @brief Adds a layer definition file to the root of the layer tree.
 *
 * This function loads a QGIS layer definition (.qlr) file and adds all
 * contained layers to the root of the current project's layer tree.
 *
 * @param layerPath Path to the layer definition file to add
 * @param absolute Whether the layerPath is absolute (true) or relative to app bundle (false)
 * @return 0 on success, non-zero error code on failure
 */
- (int) addLayerRoot:(NSString *)layerPath absolutePath:(bool)absolute;


/**
 * @brief Adds a layer definition file to a specific group in the layer tree.
 *
 * This function loads a QGIS layer definition (.qlr) file and adds all
 * contained layers to the specified group in the layer tree. The group
 * is created if it doesn't exist.
 *
 * @param layerPath Path to the layer definition file to add
 * @param expression Group path expression (e.g., "Group1|SubGroup")
 * @param absolute Whether the layerPath is absolute (true) or relative to app bundle (false)
 * @return 0 on success, non-zero error code on failure
 */
- (int) addLayerGroup:(NSString *)layerPath expression:(NSString *)expression absolutePath:(bool)absolute;


/**
 * @brief Adds a layer definition given as .qlr XML text to the root of the layer tree.
 *
 * Same as addLayerRoot, but the definition is passed as a string instead of a file.
 *
 * @param qlrXml Contents of a QGIS layer definition (.qlr) file
 * @param basePath Directory relative data sources are resolved against; nil or empty for the project's directory
 * @return 0 on success, non-zero error code on failure
 */
- (int) addLayerRootFromXml:(NSString *)qlrXml basePath:(nullable NSString *)basePath;


/**
 * @brief Adds a layer definition given as .qlr XML text to a specific group in the layer tree.
 *
 * Same as addLayerGroup, but the definition is passed as a string instead of a file.
 *
 * @param qlrXml Contents of a QGIS layer definition (.qlr) file
 * @param expression Group path expression (e.g., "Group1|SubGroup")
 * @param basePath Directory relative data sources are resolved against; nil or empty for the project's directory
 * @return 0 on success, non-zero error code on failure
 */
- (int) addLayerGroupFromXml:(NSString *)qlrXml expression:(NSString *)expression basePath:(nullable NSString *)basePath;


/**
 * @brief Gets the layer ID from a layer expression.
 *
 * This function resolves a layer expression to its actual layer ID, which can then
 * be used with other layer functions like toggleLayerVisibility, setLayerVisibility, etc.
 *
 * @param expression Layer expression (e.g., "layerName" or "Group1|SubGroup|layerName")
 * @return The layer ID, or empty string if layer not found
 */
- (NSString *) getLayerId:(NSString *)expression;


/**
 * @brief Gets the layer tree structure as a JSON string.
 *
 * Returns {"type": "LayerTree", "root": [...]}. Each node is a layer
 * (id, name, visible, layerType, layerValid, virtual) or a group (name, visible, children).
 *
 * @return JSON string representing the layer tree structure
 */
- (NSString *) getLayerTree;


/**
 * @brief Gets the visibility state of a layer by its ID.
 *
 * @param layerId The unique identifier of the layer
 * @return true if the layer is visible, false if hidden or layer not found
 */
- (bool) getLayerVisibility:(NSString *)layerId;


/**
 * @brief Sets the visibility state of a layer by its ID.
 *
 * @param layerId The unique identifier of the layer
 * @param visible true to make the layer visible, false to hide it
 */
- (void) setLayerVisibility:(NSString *)layerId visible:(bool)visible;


/**
 * @brief Toggles the visibility state of a layer by its ID.
 *
 * @param layerId The unique identifier of the layer
 * @return true if the layer is now visible after toggling, false if now hidden or layer not found
 */
- (bool) toggleLayerVisibility:(NSString *)layerId;


/**
 * @brief Gets the visibility state of a layer group by its path expression.
 *
 * @param expression Group path expression (e.g., "Group1|SubGroup")
 * @return true if the group is visible, false if hidden or group not found
 */
- (bool) getGroupVisibility:(NSString *)expression;


/**
 * @brief Sets the visibility state of a layer group by its path expression.
 *
 * @param expression Group path expression (e.g., "Group1|SubGroup")
 * @param visible true to make the group visible, false to hide it
 */
- (void) setGroupVisibility:(NSString *)expression visible:(bool)visible;


/**
 * @brief Toggles the visibility state of a layer group by its path expression.
 *
 * @param expression Group path expression (e.g., "Group1|SubGroup")
 * @return true if the group is now visible after toggling, false if now hidden or group not found
 */
- (bool) toggleGroupVisibility:(NSString *)expression;



// MARK: - ============ Canvas State ============

/**
 * @brief Gets the current map scale of a specific canvas.
 *
 * Returns the scale denominator of the map (e.g., 1000 for a 1:1000 scale map).
 * If the canvas is not found, returns a negative error code.
 *
 * @param canvasId The ID of the canvas to query
 * @return The map scale denominator, or negative error code if canvas not found
 */
- (double) getCanvasScale:(int)canvasId;


/**
 * @brief Gets the center point of a specific canvas as JSON.
 *
 * Format: {"type": "CanvasCenter", "x": <double>, "y": <double>, "crs": "<auth_id>"}
 *
 * @param canvasId The ID of the canvas to query
 * @return JSON string with center point information, or empty string if canvas not found
 */
- (NSString *) getCanvasCenter:(int)canvasId;


/**
 * @brief Gets the current extent of a specific canvas as JSON.
 *
 * Format: {"type": "CanvasExtent", "xMin": <double>, "yMin": <double>, "xMax": <double>, "yMax": <double>, "crs": "<auth_id>"}
 *
 * @param canvasId The ID of the canvas to query
 * @return JSON string with extent information, or empty string if canvas not found
 */
- (NSString *) getCanvasExtent:(int)canvasId;



// MARK: - ============ Canvas Refresh ============

/**
 * @brief Redraws a canvas using the cached layer data.
 *
 * @param canvasId The ID of the canvas to refresh, or allCanvases
 */
- (void) refreshCanvas:(CANVAS_ID)canvasId;


/**
 * @brief Redraws a canvas and re-reads all layers from their sources.
 *
 * Heavier than refreshCanvas:.
 *
 * @param canvasId The ID of the canvas to refresh, or allCanvases
 */
- (void) refreshCanvasAllLayers:(CANVAS_ID)canvasId;



// MARK: - ============ Canvas Zoom ============

/**
 * @brief Zooms in on a specific map canvas.
 *
 * @param canvasId The ID of the canvas to zoom in on, or ALL_CANVASES to zoom in on all canvases
 */
- (void) zoomIn:(int)canvasId;


/**
 * @brief Zooms out on a specific map canvas.
 *
 * @param canvasId The ID of the canvas to zoom out on, or ALL_CANVASES to zoom out on all canvases
 */
- (void) zoomOut:(int)canvasId;


/**
 * @brief Zooms a specific map canvas to a named bookmark.
 *
 * Searches for a bookmark by name (case-insensitive) and zooms the canvas
 * to that bookmark's extent. If the bookmark is not found, a warning is logged.
 *
 * @param canvasId The ID of the canvas to zoom, or ALL_CANVASES to zoom all canvases
 * @param bookmarkName The name of the bookmark to zoom to
 */
- (void) zoomCanvasToBookmark:(int)canvasId bookmarkName:(NSString *)bookmarkName;


/**
 * @brief Zooms a specific map canvas to a point at a given scale.
 *
 * Centers the canvas on the specified point and sets the map scale.
 * Coordinates should be in the project's coordinate reference system.
 *
 * @param canvasId The ID of the canvas to zoom, or ALL_CANVASES to zoom all canvases
 * @param x The X coordinate of the center point (in project CRS)
 * @param y The Y coordinate of the center point (in project CRS)
 * @param scale The map scale denominator (e.g., 1000 for 1:1000)
 */
- (void) zoomCanvasToPoint:(int)canvasId x:(double)x y:(double)y scale:(double)scale;


/**
 * @brief Zooms the canvas to the visible extent of all layers.
 *
 * This function adjusts the canvas view to show the combined extent of all
 * visible layers in the project.
 *
 * @param canvasId The ID of the canvas to zoom, or ALL_CANVASES to zoom all canvases
 */
- (void) zoomCanvasToVisibleExtent:(int)canvasId;


/**
 * @brief Zooms a specific map canvas to the project's configured extent.
 *
 * Uses the preset full extent from the project's view settings (configured in
 * QGIS Desktop under Project -> Properties -> View Settings). If no project extent
 * is configured, this function is a no-op.
 *
 * @param canvasId The ID of the canvas to zoom, or ALL_CANVASES to zoom all canvases
 */
- (void) zoomCanvasToProjectExtent:(int)canvasId;


/**
 * @brief Zooms a specific map canvas to a rectangular extent.
 *
 * Sets the canvas extent to the specified rectangle.
 * Coordinates should be in the project's coordinate reference system.
 *
 * @param canvasId The ID of the canvas to zoom, or ALL_CANVASES to zoom all canvases
 * @param minX The minimum X coordinate (in project CRS)
 * @param minY The minimum Y coordinate (in project CRS)
 * @param maxX The maximum X coordinate (in project CRS)
 * @param maxY The maximum Y coordinate (in project CRS)
 */
- (void) zoomCanvasToRectangle:(int)canvasId xMin:(double)minX yMin:(double)minY xMax:(double)maxX yMax:(double)maxY;


/**
 * @brief Moves a specific map canvas view upward.
 *
 * @param canvasId The ID of the canvas to move, or ALL_CANVASES to move all canvases
 */
- (void) moveUp:(int)canvasId;


/**
 * @brief Moves a specific map canvas view downward.
 *
 * @param canvasId The ID of the canvas to move, or ALL_CANVASES to move all canvases
 */
- (void) moveDown:(int)canvasId;


/**
 * @brief Moves a specific map canvas view to the left.
 *
 * @param canvasId The ID of the canvas to move, or ALL_CANVASES to move all canvases
 */
- (void) moveLeft:(int)canvasId;


/**
 * @brief Moves a specific map canvas view to the right.
 *
 * @param canvasId The ID of the canvas to move, or ALL_CANVASES to move all canvases
 */
- (void) moveRight:(int)canvasId;



// MARK: -============ Feature Queries ============

/**
 * @brief Queries features using a SQL query.
 *
 * This function executes a SQL query against project layers using QGIS virtual
 * layer functionality. Results are returned as a GeoJSON string containing
 * matching features with their attributes and geometry.
 *
 * For large result sets, consider using queryFeaturesResultSet() instead.
 *
 * @param query SQL query string (e.g., "SELECT * FROM my_layer WHERE name = 'value'")
 * @return GeoJSON string containing matching features, or empty string on error
 */
- (NSString *) queryFeaturesJSON:(NSString *)query;


/**
 * @brief Queries features and returns a result set handle for paginated access.
 *
 * Unlike queryFeaturesJson() which returns all results as a single JSON string,
 * this returns a handle that can be used to fetch results in batches.
 * Use this for large result sets that shouldn't be serialized at once.
 *
 * @param query SQL query string (e.g., "SELECT * FROM my_layer WHERE ...")
 * @return Result set ID on success (>= 2000), -1 on error
 */
- (RESULTSET_ID) queryFeaturesResultSet:(NSString *)query;



// MARK: - ============ Feature Identification ============

/**
 * @brief Registers a callback for feature identification on a specific canvas.
 *
 * The callback function will be invoked when a feature is identified (tapped)
 * on the specified map canvas. The callback receives feature information as JSON.
 *
 * For large result sets, consider using registerCanvasIdentificationCallbackResultSet() instead.
 *
 * @param canvasId The ID of the canvas to register the callback for, or ALL_CANVASES for all canvases
 * @param completion Called with the identification result as GeoJSON FeatureCollection
 */
- (void) registerCanvasIdentificationCallbackJSON:(int)canvasId completion:(void (^)(NSString* json)) completion;


/**
 * @brief Registers a callback for feature identification that returns a result set handle.
 *
 * The callback function will be invoked when a feature is identified (tapped)
 * on the specified map canvas. The callback receives a result set ID that can be
 * used with fetchResultSetBatch() for paginated access to the identified features.
 *
 * @param canvasId The ID of the canvas to register the callback for, or ALL_CANVASES for all canvases
 * @param completion Called with the result set ID
 */
- (void) registerCanvasIdentificationCallbackResultSet:(int)canvasId completion:(void (^)(RESULTSET_ID resultSetId))completion;



// MARK: - ============ Canvas Listeners ============
// Only the first registration of each listener reaches the runtime; later calls just replace
// the completion. Pass allCanvases so canvases created later (e.g. after destroyWidget) are observed too.

/**
 * @brief Registers a callback fired on every map interaction (pan/zoom/move/scale/rotate).
 *
 * @param canvasId The ID of the canvas to observe, or ALL_CANVASES
 * @param completion Called with (canvasId, CanvasState JSON)
 */
- (void)registerCanvasExtentChangedCallback:(int)canvasId completion:(void (^)(int canvasId, NSString *stateJson))completion;


/**
 * @brief Registers a callback fired when a canvas starts or finishes rendering.
 *
 * @param canvasId The ID of the canvas to observe, or ALL_CANVASES
 * @param completion Called with (canvasId, isRendering)
 */
- (void)registerCanvasRenderingChangedCallback:(int)canvasId completion:(void (^)(int canvasId, bool isRendering))completion;


/**
 * @brief Registers a callback fired when the runtime transitions between busy and idle.
 *
 * @param completion Called with (busy)
 */
- (void)registerRuntimeBusyChangedCallback:(void (^)(bool busy))completion;



// MARK: - ============ Virtual Layer Management ============

/**
 * @brief Creates a virtual layer from a SQL query and adds it to the project.
 *
 * This function creates a QGIS virtual layer based on the provided SQL query,
 * optionally applies a .qml style file, and adds it to the current project's
 * layer tree. The layer appears on all active map canvases.
 *
 * @param query SQL query defining the virtual layer
 * @param name Display name for the virtual layer
 * @param stylePath Path to a .qml style file (empty for no style)
 * @param absolute Whether the stylePath is absolute (true) or relative to app bundle (false)
 * @return Layer ID string on success, empty string on failure
 */
- (NSString *) addVirtualLayer:(NSString *)query name:(NSString *)name stylePath:(NSString *)stylePath absolute:(bool)absolute;


/**
 * @brief Removes a virtual layer from the project.
 *
 * @param layerId The layer ID (as returned by addVirtualLayer or getLayerId)
 * @return 0 on success, non-zero error code on failure
 */
- (int) removeVirtualLayer:(NSString *)layerId;


/**
 * @brief Updates the SQL query of an existing virtual layer.
 *
 * Changes the data source query while preserving the layer's style and position
 * in the layer tree.
 *
 * @param layerId The layer ID of the virtual layer to update
 * @param query New SQL query for the virtual layer
 * @return 0 on success, non-zero error code on failure
 */
- (int) setVirtualLayerSql:(NSString *)layerId query:(NSString *)query;


/**
 * @brief Applies a .qml style file to an existing virtual layer.
 *
 * @param layerId The layer ID of the virtual layer to style
 * @param stylePath Path to the .qml style file
 * @param absolute Whether the stylePath is absolute (true) or relative to app bundle (false)
 * @return 0 on success, non-zero error code on failure
 */
- (int) setVirtualLayerStyle:(NSString *)layerId stylePath:(NSString *)stylePath absolute:(bool)absolute;



// MARK: - ============ Layer Styling ============

/**
 * @brief Applies a style given as .qml XML text to any layer.
 *
 * @param layerId The layer ID (as returned by getLayerId, getLayerTree or addVirtualLayer)
 * @param qmlXml Contents of a QGIS style (.qml) file
 * @return 0 on success, non-zero error code on failure
 */
- (int) setLayerStyle:(NSString *)layerId qmlXml:(NSString *)qmlXml;


/**
 * @brief Applies a .qml style file to any layer.
 *
 * Unlike setVirtualLayerStyle, this accepts every layer of the project. The given file
 * is always the one applied, even when the layer's data source stores a default style.
 *
 * @param layerId The layer ID (as returned by getLayerId, getLayerTree or addVirtualLayer)
 * @param stylePath Path to the .qml style file
 * @param absolute Whether the stylePath is absolute (true) or relative to app bundle (false)
 * @return 0 on success, non-zero error code on failure
 */
- (int) setLayerStyleFile:(NSString *)layerId stylePath:(NSString *)stylePath absolutePath:(bool)absolute;



// MARK: - ============ Feature Selection ============

/**
 * @brief Selects features in a vector layer by their feature IDs.
 *
 * Selected features are highlighted in the layer's selection color on every
 * canvas displaying the layer.
 *
 * @param layerId The QGIS layer ID of the target vector layer
 * @param fidsJson JSON array of feature IDs, e.g. "[1,2,3]"
 * @param behavior Selection behavior: 0=Set, 1=Add, 2=Intersect, 3=Remove
 * @return 0 on success, -1 layer not found / not a vector layer, -2 fidsJson is not a JSON array of integers
 */
- (int) selectFeatures:(NSString *) layerId fidsJson:(NSString *)fidsJson behavior:(int)behavior;

/**
 * @brief Selects features in a vector layer matching a QGIS expression.
 *
 * @param layerId The QGIS layer ID of the target vector layer
 * @param expression QGIS expression (e.g. "status = 'open'")
 * @param behavior Selection behavior: 0=Set, 1=Add, 2=Intersect, 3=Remove
 * @return 0 on success, -1 layer not found / not a vector layer, -2 expression has a parser error
 */
- (int) selectFeaturesByExpression:(NSString *) layerId expression:(NSString *)expression behavior:(int) behavior;

/**
 * @brief Selects all features in a vector layer.
 *
 * @param layerId The QGIS layer ID of the target vector layer
 * @return 0 on success, non-zero error code on failure
 */
- (int) selectAllFeatures:(NSString *) layerId;

/**
 * @brief Inverts the selection of a vector layer.
 *
 * @param layerId The QGIS layer ID of the target vector layer
 * @return 0 on success, non-zero error code on failure
 */
- (int) invertSelection:(NSString *) layerId;

/**
 * @brief Clears the selection of a vector layer.
 *
 * @param layerId The QGIS layer ID of the target vector layer
 * @return 0 on success, non-zero error code on failure
 */
- (int) clearSelection:(NSString *) layerId;

/**
 * @brief Gets the IDs of the selected features in a vector layer as JSON.
 *
 * @param layerId The QGIS layer ID of the target vector layer
 * @return JSON object {"type":"SelectedFeatures","layerId":...,"count":N,"fids":[...]}, or empty string on error
 */
- (NSString *) getSelectedFeatureIds:(NSString *) layerId;

/**
 * @brief Gets the number of selected features in a vector layer.
 *
 * @param layerId The QGIS layer ID of the target vector layer
 * @return Selected feature count, or -1 on error
 */
- (int) getSelectedFeatureCount:(NSString *) layerId;

/**
 * @brief Zooms a canvas to the bounding box of the selected features of a layer.
 *
 * @param canvasId The ID of the canvas to zoom, or ALL_CANVASES
 * @param layerId The QGIS layer ID of the target vector layer
 */
- (void) zoomCanvasToSelection:(int) canvasId layerId:(NSString*) layerId;



// MARK: - ============ Scripting ============

/**
 * @brief Runs JavaScript inside the runtime, next to the QGIS project and the map canvases.
 *
 * The source is the body of `function(args) { ... }`: use `return` to hand a value back
 * and `args` to read the parsed argsJson. The script sees `qgisProject`, `iface`, `qfe`,
 * `console`, the QField utility singletons (`LayerUtils`, ...) and the `Qgis` enums.
 * Engine state persists between calls until resetScriptEngine or stop.
 *
 * Call from the main thread; a long script blocks the UI. Scripts carry host-level trust.
 *
 * @param source JavaScript function body
 * @param argsJson JSON object or array passed as `args`; nil or empty means `{}`
 * @return ScriptResult JSON envelope, never empty:
 *         {"type": "ScriptResult", "ok": bool, "value" + "valueType" | "error": ..., "console": [...], "durationMs": number}
 */
- (NSString *) runScript:(NSString *)source argsJson:(nullable NSString *)argsJson;


/**
 * @brief Reads a JavaScript file and runs it like runScript. Errors name the file in error.fileName.
 *
 * Call from the main thread.
 *
 * @param path Path to the script file
 * @param absolute Whether the path is absolute (true) or relative to the framework resources (false)
 * @param argsJson JSON object or array passed as `args`; nil or empty means `{}`
 * @return ScriptResult JSON envelope, never empty. A missing file is an error with phase "host".
 */
- (NSString *) runScriptFile:(NSString *)path absolutePath:(bool)absolute argsJson:(nullable NSString *)argsJson;


/**
 * @brief Destroys the script engine and everything scripts defined in it.
 *
 * The engine is recreated on the next runScript call.
 */
- (void) resetScriptEngine;


@end

NS_ASSUME_NONNULL_END
