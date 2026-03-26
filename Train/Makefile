
PYTHON := python

CSV := rawdata/$(DATASET).csv

DATA_FOLDER := data/$(DATASET)
MODEL_FOLDER := models/$(DATASET)
OUTPUT_FOLDER := output/$(DATASET)

OUTPUT := $(DATA_FOLDER)/dataset.npz
METADATA := $(DATA_FOLDER)/dataset_metadata.json

PROXIMITY_MODEL_OUT := $(MODEL_FOLDER)/proximity_model.keras
PROXIMITY_MODEL_WEIGHTS := $(MODEL_FOLDER)/proximity_weights.json
PROXIMITY_MODEL_METRICS := $(MODEL_FOLDER)/proximity_metrics.json

HORIZONTAL_MODEL_OUT := $(MODEL_FOLDER)/horizontal_model.keras
HORIZONTAL_MODEL_WEIGHTS := $(MODEL_FOLDER)/horizontal_weights.json
HORIZONTAL_MODEL_METRICS := $(MODEL_FOLDER)/horizontal_metrics.json

HORIZONTAL_WEIGHTS_OUTPUT_CPP := $(OUTPUT_FOLDER)/horizontal_model_weights.cpp
PROXIMITY_WEIGHTS_OUTPUT_CPP := $(OUTPUT_FOLDER)/proximity_model_weights.cpp

.PHONY: all preprocess train output clean

preprocess: $(CSV)
	mkdir -p $(DATA_FOLDER)
	$(PYTHON) preprocess.py $(CSV) \
		--output $(OUTPUT) \
		--metadata $(METADATA) \
		--sort-method left_to_right \
		--split-method stratified_chunks \
		--chunk-size 10
# 	$(PYTHON) preprocess.py $(CSV) \
# 		--output $(OUTPUT) \
# 		--metadata $(METADATA) \
# 		--sort-method left_to_right

train: preprocess
	mkdir -p $(MODEL_FOLDER)
	$(PYTHON) train_horizontal.py $(OUTPUT) \
		--model-out $(HORIZONTAL_MODEL_OUT) \
		--weights-out $(HORIZONTAL_MODEL_WEIGHTS) \
		--metrics-out $(HORIZONTAL_MODEL_METRICS)
	$(PYTHON) train_proximity.py $(OUTPUT) \
		--model-out $(PROXIMITY_MODEL_OUT) \
		--weights-out $(PROXIMITY_MODEL_WEIGHTS) \
		--metrics-out $(PROXIMITY_MODEL_METRICS)

output: train
	mkdir -p $(OUTPUT_FOLDER)
	$(PYTHON) export_vex_weights.py $(HORIZONTAL_MODEL_WEIGHTS) \
		--symbol-prefix horizontal \
		--header-path horizontal_model_weights.h \
		--cpp-out $(HORIZONTAL_WEIGHTS_OUTPUT_CPP) \
		--network-symbol HORIZONTAL_NETWORK_DEF
	$(PYTHON) export_vex_weights.py $(PROXIMITY_MODEL_WEIGHTS) \
		--symbol-prefix proximity \
		--header-path proximity_model_weights.h \
		--cpp-out $(PROXIMITY_WEIGHTS_OUTPUT_CPP) \
		--network-symbol PROXIMITY_NETWORK_DEF

all: preprocess train output

clean:
	rm -rf $(DATA_FOLDER)
	rm -rf $(MODEL_FOLDER)
	rm -rf $(OUTPUT_FOLDER)
	