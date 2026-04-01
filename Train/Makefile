
PYTHON := python

TRAINING := rawdata/$(DATASET)/training.csv
VALIDATION := rawdata/$(DATASET)/validation.csv

DATA_FOLDER := data/$(DATASET)
MODEL_FOLDER := models/$(DATASET)
OUTPUT_FOLDER := output/$(DATASET)

OUTPUT := $(DATA_FOLDER)/dataset.npz
METADATA := $(DATA_FOLDER)/dataset_metadata.json
LABELED_CSV := $(DATA_FOLDER)/labeled.csv

PROXIMITY_MODEL_OUT := $(MODEL_FOLDER)/proximity_model.keras
PROXIMITY_MODEL_WEIGHTS := $(MODEL_FOLDER)/proximity_weights.json
PROXIMITY_MODEL_METRICS := $(MODEL_FOLDER)/proximity_metrics.json

HORIZONTAL_MODEL_OUT := $(MODEL_FOLDER)/horizontal_model.keras
HORIZONTAL_MODEL_WEIGHTS := $(MODEL_FOLDER)/horizontal_weights.json
HORIZONTAL_MODEL_METRICS := $(MODEL_FOLDER)/horizontal_metrics.json

CATEGORIZED_CSV := $(MODEL_FOLDER)/categorized.csv

HORIZONTAL_WEIGHTS_OUTPUT_CPP := $(OUTPUT_FOLDER)/horizontal_model_weights.cpp
PROXIMITY_WEIGHTS_OUTPUT_CPP := $(OUTPUT_FOLDER)/proximity_model_weights.cpp

.PHONY: all preprocess train output clean

preprocess: $(TRAINING) $(VALIDATION)
	mkdir -p $(DATA_FOLDER)
	$(PYTHON) preprocess.py $(TRAINING) $(VALIDATION) \
		--output $(OUTPUT) \
		--metadata $(METADATA) \
		--labeled-csv $(LABELED_CSV) \
		--sort-method left_to_right

train: preprocess
	mkdir -p $(MODEL_FOLDER)
	$(PYTHON) train.py $(OUTPUT) $(LABELED_CSV) \
		--horizontal-model-out $(HORIZONTAL_MODEL_OUT) \
		--horizontal-weights-out $(HORIZONTAL_MODEL_WEIGHTS) \
		--horizontal-metrics-out $(HORIZONTAL_MODEL_METRICS)\
		--proximity-model-out $(PROXIMITY_MODEL_OUT) \
		--proximity-weights-out $(PROXIMITY_MODEL_WEIGHTS) \
		--proximity-metrics-out $(PROXIMITY_MODEL_METRICS) \
		--predictions-csv-out $(CATEGORIZED_CSV)
# 	$(PYTHON) train_horizontal.py $(OUTPUT) \
# 		--model-out $(HORIZONTAL_MODEL_OUT) \
# 		--weights-out $(HORIZONTAL_MODEL_WEIGHTS) \
# 		--metrics-out $(HORIZONTAL_MODEL_METRICS)
# 	$(PYTHON) train_proximity.py $(OUTPUT) \
# 		--model-out $() \
# 		--weights-out $() \
# 		--metrics-out $()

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
	
